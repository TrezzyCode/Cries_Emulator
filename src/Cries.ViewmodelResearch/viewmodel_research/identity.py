"""Conservative OFFLINE OpenGL identity model. No hooks, writes or transforms."""
from dataclasses import dataclass, field
import hashlib

@dataclass(eq=False)
class Group:
    serial: int
    shaders: dict = field(default_factory=dict)
    programs: dict = field(default_factory=dict)
    trusted: bool = True

@dataclass(eq=False)
class Context:
    serial: int
    handle: int
    group: Group
    active: object = None

@dataclass(eq=False)
class Shader:
    serial: int
    handle: int
    kind: str
    digest: str = ''
    source_call: int = 0
    compiled_digest: str = ''
    compiled_source_call: int = 0
    compile_status: object = None
    delete_pending: bool = False
    attachments: int = 0

@dataclass(eq=False)
class Program:
    serial: int
    handle: int
    shaders: list = field(default_factory=list)
    link_version: int = 0
    executable: object = None
    confirmed: bool = False
    deleted: bool = False

@dataclass(frozen=True)
class Executable:
    program_serial: int
    link_version: int
    link_call: int
    sources: tuple

    @property
    def fingerprint(self):
        if len(self.sources) != 2:
            return None
        parts = dict((kind, digest) for kind, digest, _ in self.sources)
        if set(parts) != {'GL_VERTEX_SHADER', 'GL_FRAGMENT_SHADER'} or not all(parts.values()):
            return None
        return parts['GL_VERTEX_SHADER'] + ':' + parts['GL_FRAGMENT_SHADER']

class Identity:
    def __init__(self):
        self.serial = 0
        self.contexts = {}
        self.threads = {}
        self.issues = []

    def next_serial(self):
        self.serial += 1
        return self.serial

    def create_context(self, handle, share=0):
        if not handle:
            return
        if handle in self.contexts:
            self.contexts[handle].group.trusted = False
            self.issues.append('context_handle_recreated_without_delete')
            self.delete_context(handle)
        if share and share not in self.contexts:
            group = Group(self.next_serial(), trusted=False)
            self.issues.append('unknown_share_context')
        else:
            group = self.contexts[share].group if share else Group(self.next_serial())
        self.contexts[handle] = Context(self.next_serial(), handle, group)

    def share(self, first, second, succeeded=True):
        if not succeeded:
            return
        a, b = self.contexts.get(first), self.contexts.get(second)
        if a is None or b is None:
            for c in (a,b):
                if c: c.group.trusted = False
            self.issues.append('unknown_share_endpoint')
            return
        if a.group is b.group:
            return
        ga, gb = a.group, b.group
        populated = lambda g: bool(g.shaders or g.programs)
        if populated(ga) and populated(gb):
            ga.trusted = gb.trusted = False
            self.issues.append('populated_share_merge_not_supported')
            return
        keep, old = (ga,gb) if populated(ga) or not populated(gb) else (gb,ga)
        keep.trusted = keep.trusted and old.trusted
        for c in self.contexts.values():
            if c.group is old: c.group = keep

    def make_current(self, thread, handle, succeeded=True):
        # Ambiguous/failed transitions suspend recognition until a known success.
        self.threads[thread] = self.contexts.get(handle) if succeeded and handle else None

    def delete_context(self, handle, succeeded=True):
        if not succeeded:
            return
        old = self.contexts.pop(handle, None)
        for t,c in self.threads.items():
            if c is old: self.threads[t] = None

    def context(self, thread):
        c = self.threads.get(thread)
        return c if c and c.group.trusted else None

    def create_shader(self, thread, handle, kind):
        c = self.context(thread)
        if not c or not handle: return
        if handle in c.group.shaders:
            c.group.trusted = False
            self.issues.append('live_shader_handle_collision')
            return
        c.group.shaders[handle] = Shader(self.next_serial(), handle, kind)

    def source(self, thread, handle, text, call):
        c = self.context(thread)
        s = c.group.shaders.get(handle) if c else None
        if s:
            s.digest = hashlib.sha256(text.encode()).hexdigest()
            s.source_call = call

    def delete_shader(self, thread, handle):
        c = self.context(thread)
        s = c.group.shaders.get(handle) if c else None
        if s:
            s.delete_pending = True
            self.release_shader(c.group, s)

    def compile(self, thread, handle):
        c = self.context(thread)
        s = c.group.shaders.get(handle) if c else None
        if s:
            s.compiled_digest = s.digest
            s.compiled_source_call = s.source_call
            s.compile_status = None

    def compile_status(self, thread, handle, succeeded):
        c = self.context(thread)
        s = c.group.shaders.get(handle) if c else None
        if s: s.compile_status = succeeded

    @staticmethod
    def release_shader(group, shader):
        if shader.delete_pending and shader.attachments == 0:
            if group.shaders.get(shader.handle) is shader:
                del group.shaders[shader.handle]

    def create_program(self, thread, handle):
        c = self.context(thread)
        if not c or not handle: return
        if handle in c.group.programs:
            c.group.trusted = False
            self.issues.append('live_program_handle_collision')
            return
        c.group.programs[handle] = Program(self.next_serial(), handle)

    def attach(self, thread, program, shader):
        c = self.context(thread)
        p = c.group.programs.get(program) if c else None
        s = c.group.shaders.get(shader) if c else None
        if p and s and s not in p.shaders:
            p.shaders.append(s)
            s.attachments += 1
        elif p and s is None:
            p.confirmed = False
            c.group.trusted = False
            self.issues.append('unknown_attached_shader')

    def detach(self, thread, program, shader):
        c = self.context(thread)
        p = c.group.programs.get(program) if c else None
        if p:
            for s in list(p.shaders):
                if s.handle == shader:
                    p.shaders.remove(s)
                    s.attachments -= 1
                    self.release_shader(c.group, s)

    def link(self, thread, program, call):
        c = self.context(thread)
        p = c.group.programs.get(program) if c else None
        if p:
            p.link_version += 1
            p.confirmed = False
            p.executable = Executable(p.serial, p.link_version, call,
                tuple(sorted((s.kind,s.compiled_digest if s.compile_status is not False else '',s.compiled_source_call) for s in p.shaders)))

    def link_status(self, thread, program, succeeded):
        c = self.context(thread)
        p = c.group.programs.get(program) if c else None
        if p: p.confirmed = bool(succeeded and p.executable and p.executable.fingerprint)

    def use(self, thread, program):
        c = self.context(thread)
        if c: c.active = c.group.programs.get(program)

    def delete_program(self, thread, program):
        c = self.context(thread)
        p = c.group.programs.pop(program, None) if c else None
        if p:
            # Deliberately stop recognition of a deletion-pending executable.
            p.deleted = True
            p.confirmed = False
            for s in p.shaders:
                s.attachments -= 1
                self.release_shader(c.group,s)
            p.shaders.clear()

    def resolve(self, thread, program=None):
        c = self.context(thread)
        p = (c.group.programs.get(program) if program is not None else c.active) if c else None
        if p and p.confirmed and not p.deleted and p.executable:
            return c,p.executable
        return None
