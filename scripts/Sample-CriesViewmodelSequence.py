"""Bounded OFFLINE authored events; no game action detector or runtime admission."""
import bisect
import copy
import math
import re


def number(value,low,high):
    return type(value) in (float,int) and low<=value<=high and math.isfinite(value)


def blend_pose(g, source, target, amount):
    if not number(amount,0,1) or len(source)!=len(target):
        raise ValueError('Bounded local pose blend required')
    if amount in (0,1):return copy.deepcopy(source if amount==0 else target)
    result=[]
    for a,b in zip(source,target):
        if 'matrix' in a or 'matrix' in b:
            if a!=b:raise ValueError('No matrix decomposition or matrix interpolation')
            result.append(copy.deepcopy(a));continue
        result.append(dict(translation=tuple(x+(y-x)*amount for x,y in zip(a['translation'],b['translation'])),
                           rotation=g.sample(([0,1],[a['rotation'],b['rotation']],'LINEAR'),amount,True),
                           scale=tuple(x+(y-x)*amount for x,y in zip(a['scale'],b['scale']))))
    return result


class Sequence:
    def __init__(self,g,arms,weapons,animations,plan,attachment_basis='source2-export'):
        fields={'schema','mode','armsSha256','animationsSha256','weapons','fps','frames','events'}
        if (type(plan) is not dict or set(plan)!=fields or type(plan['schema']) is not int or plan['schema']!=1
                or plan['mode']!='offline-authored-timeline' or plan['armsSha256']!=arms.content_sha256
                or plan['animationsSha256']!=animations.content_sha256
                or type(plan['fps']) is not int or not 15<=plan['fps']<=120
                or type(plan['frames']) is not int or not 2<=plan['frames']<=600
                or type(plan['weapons']) is not dict or not 1<=len(plan['weapons'])<=4
                or set(plan['weapons'])!=set(weapons) or attachment_basis not in ('direct','source2-export')
                or type(plan['events']) is not list or not 1<=len(plan['events'])<=32):
            raise ValueError('Explicit pinned bounded offline timeline required')
        self.g,self.arms,self.weapons=g,arms,weapons
        self.fps,self.frames=plan['fps'],plan['frames'];self.duration=(self.frames-1)/self.fps
        self.order=list(plan['weapons']);self.library={};self.bases={};self.states=[];self.times=[]
        for name,entry in plan['weapons'].items():
            if (not re.fullmatch('[a-z][a-z0-9-]{0,31}',name) or type(entry) is not dict
                    or set(entry)!={'modelSha256','clips'} or entry['modelSha256']!=weapons[name].content_sha256
                    or type(entry['clips']) is not list or not 1<=len(entry['clips'])<=32
                    or any(type(clip) is not str or not 1<=len(clip)<=128 for clip in entry['clips'])
                    or len(set(entry['clips']))!=len(entry['clips'])):
                raise ValueError('Pinned model and explicit unique clip list required')
            for clip in entry['clips']:
                if clip not in self.library:
                    if len(self.library)>=32:raise ValueError('Unique clip budget')
                    self.library[clip]=g.tracks(animations,clip)
                tracks,duration=self.library[clip]
                basis=g.source2_viewmodel_basis_inverse(arms,weapons[name],tracks) if attachment_basis=='source2-export' else g.IDENTITY
                if name in self.bases and self.bases[name]!=basis:raise ValueError('Changing export basis')
                self.bases[name]=basis
                # Validate every explicitly admitted source clip against both actual rigs.
                for model in (arms,weapons[name]):
                    for time in (0,duration):g.globals_at(model,tracks,time,True)
        generation=0
        for event in plan['events']:
            if type(event) is not dict or not number(event.get('at'),0,self.duration):
                raise ValueError('Bounded event time required')
            at=event['at']
            if self.times and at<=self.times[-1] or not self.times and at!=0:
                raise ValueError('Events must start at zero and strictly increase')
            if event.get('kind')=='original' and set(event)=={'at','kind'}:
                state=dict(at=at,kind='original',generation=generation);generation+=1
            elif (event.get('kind')=='clip' and set(event)=={'at','kind','weapon','clip','blend','loop'}
                    and type(event['weapon']) is str and event['weapon'] in weapons
                    and type(event['clip']) is str and event['clip'] in plan['weapons'][event['weapon']]['clips']
                    and number(event['blend'],0,.5) and type(event['loop']) is bool):
                previous=self.states[-1] if self.states else None
                if previous and previous['kind']=='clip' and previous['weapon']!=event['weapon']:
                    raise ValueError('Different weapon needs explicit original-render handoff')
                continuous=previous is not None and previous['kind']=='clip'
                if not continuous and event['blend']!=0:raise ValueError('Cannot blend an unknown original pose')
                if not continuous:generation+=1
                state=dict(event,generation=generation,from_arm=None,from_weapon=None)
                if continuous and event['blend']>0:
                    state['from_arm']=self.evaluate(previous,at,arms)
                    state['from_weapon']=self.evaluate(previous,at,weapons[event['weapon']])
                if event['loop']:self.check_loop(event['weapon'],event['clip'])
            else:
                raise ValueError('Explicit known clip or original-render event required')
            self.states.append(state);self.times.append(at)
        active=next((s for s in self.states if s['kind']=='clip'),None)
        if active is None:raise ValueError('At least one explicitly selected clip required')
        self.carrier_arm=self.evaluate(active,active['at'],arms)
        self.carrier_weapons={name:g.local_pose_at(weapons[name],self.library[plan['weapons'][name]['clips'][0]][0],0,True) for name in self.order}

    def check_loop(self,weapon,clip):
        tracks,duration=self.library[clip]
        for model in (self.arms,self.weapons[weapon]):
            a=self.g.local_pose_at(model,tracks,0,True);b=self.g.local_pose_at(model,tracks,duration,True)
            for first,last in zip(a,b):
                if 'matrix' in first:
                    if first!=last:raise ValueError('Static matrix loop disagreement')
                elif (math.dist(first['translation'],last['translation'])>.002
                      or max(abs(x-y) for x,y in zip(first['scale'],last['scale']))>.001
                      or abs(sum(x*y for x,y in zip(self.g.unit(first['rotation']),self.g.unit(last['rotation']))))<math.cos(math.radians(1))):
                    raise ValueError('Loop endpoint mismatch; no fabricated loop seam')

    def evaluate(self,state,time,model):
        tracks,duration=self.library[state['clip']];local=time-state['at']
        local=local%duration if state['loop'] and duration>0 else min(local,duration)
        pose=self.g.local_pose_at(model,tracks,max(0,local),True)
        if state['blend']>0:
            amount=min(1,max(0,(time-state['at'])/state['blend']))
            source=state['from_arm'] if model is self.arms else state['from_weapon']
            pose=blend_pose(self.g,source,pose,amount*amount*(3-2*amount))
        return pose

    def pose_at(self,time):
        if not number(time,0,self.duration):raise ValueError('Bounded timeline sample required')
        state=self.states[bisect.bisect_right(self.times,time)-1]
        if state['kind']=='original':
            return dict(weapon=None,generation=state['generation'],arm=copy.deepcopy(self.carrier_arm),
                        weapons=copy.deepcopy(self.carrier_weapons),originalRequested=True)
        weapon=state['weapon'];poses=copy.deepcopy(self.carrier_weapons)
        poses[weapon]=self.evaluate(state,time,self.weapons[weapon])
        return dict(weapon=weapon,generation=state['generation'],arm=self.evaluate(state,time,self.arms),
                    weapons=poses,originalRequested=False)

    def report(self):
        return dict(mode='offline-authored-timeline',frames=self.frames,fps=self.fps,durationSeconds=self.duration,
                    weapons=self.order,events=[{k:v for k,v in s.items() if k not in ('from_arm','from_weapon')} for s in self.states],
                    gameActionEvidence=False,velocityContinuity=False,runtimeChanged=False)
