"""Process adapter for the installed Bozhou runtime. No tokens or conversation logs."""
import sys
import json
import fcntl
import contextlib
import secrets
import subprocess
from pathlib import Path, PurePosixPath

LAB = Path("/opt/worktree-lab")
sys.path.insert(0, str(LAB))
from instance import DockerInstance, CATALOG, accounts, windows_path, require, LOCK, DESK


def announce(**data):
    print(json.dumps({"bozhou": data}, ensure_ascii=True), flush=True)


def project(container):
    return next(Path(m["Source"]) for m in container["mounts"] if m["Destination"] == "/workspace")


def instance(account, folder):
    return DockerInstance(account["id"], account["provider"], account["lane"], account["memory"],
                          account["access"], str(folder), secrets.token_hex(5),
                          account.get("hostCommands", True), auto_run=account.get("autoRunHostCommands",False),
                          host_shell=account.get("hostShell", "bash"))


def visible():
    return {a["id"]: a for a in accounts().values() if not a.get("hidden")}


def catalogue(pool):
    directory = windows_path(DESK)
    records = []
    for a in pool.values():
        obj = instance(a, ".")
        record = {k: a.get(k) for k in ("id","provider","name","folder","access","hostShell","hostCommands",
                                      "memory","login","plan","quotas","updated","lane","autoRunHostCommands")}
        record["defaultFolder"] = a["folder"]
        active = obj.running()
        if active:
            labels = active["labels"]
            kind = labels["io.bozhou.kind"]
            record["busy"] = kind not in {"window","hold"}
            if not record["busy"]:
                record.update(folder=windows_path(project(active)), access=labels["io.bozhou.access"],
                              hostCommands=labels.get("io.bozhou.host") == "true",
                              hostShell=labels.get("io.bozhou.shell","bash"), attached=True)
        records.append(record)
    announce(home=directory, accounts=records)


def transport(a, folder):
    # Resolve an existing mount exactly. A changed project must not silently fall
    # back to the old cwd. Never restart a terminal or create a second container.
    windows_path(folder)
    runtime = instance(a,folder)
    LOCK.mkdir(exist_ok=True,mode=0o700)
    with (LOCK/("chat-"+a["id"])).open("a") as lock:
        try:
            fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except BlockingIOError:
            raise SystemExit(51)
        active = runtime.running()
        cwd = PurePosixPath("/workspace")
        stack = contextlib.ExitStack()
        with stack:
            if active:
                labels = active["labels"]
                kind = labels["io.bozhou.kind"]
                require(kind in ("window", "hold"),45)
                runtime.host = labels.get("io.bozhou.host") == "true"
                require(not runtime.host or labels.get("io.bozhou.transport") == "ssh-v1",47)
                runtime.scope = labels["io.bozhou.access"]
                runtime.host_shell = labels.get("io.bozhou.shell","bash")
                runtime.roots = [m["Destination"] for m in active["mounts"]
                                 if len(m["Destination"])==6 and m["Destination"].startswith("/mnt/")]
                base = project(active)
                if folder.is_relative_to(base):
                    cwd = cwd/folder.relative_to(base)
                elif any(folder.is_relative_to(r) for r in runtime.roots):
                    cwd = folder
                else:
                    raise SystemExit(52)
                if kind=="hold" and runtime.host:
                    # A held container has no host channel until a window is attached.
                    session = stack.enter_context((LOCK/("session-"+a["id"])).open("a"))
                    try:
                        fcntl.flock(session, fcntl.LOCK_EX|fcntl.LOCK_NB)
                    except BlockingIOError:
                        pass
                    else:
                        from instance import command_channel
                        stack.enter_context(command_channel(runtime.ipc,a["name"],runtime.scope,base,
                                                            runtime.auto_run,runtime.roots,runtime.host_shell))
            if runtime.scope=="all" and not active:
                drives=subprocess.check_output(["powershell.exe","-NoProfile","-NonInteractive","-Command",
                    "[IO.DriveInfo]::GetDrives() | Where-Object { $_.DriveType -eq 'Fixed' -and $_.IsReady } | ForEach-Object { $_.Name[0] }"],text=True)
                runtime.drives="".join(drives.split()).lower()
                roots=["/mnt/"+d for d in runtime.drives]
            else:
                roots=runtime.roots
            profile = CATALOG["clients"][runtime.client]
            options = profile.get("code_host",[]) if runtime.host else []
            if runtime.client=="codex":
                cmd=[*profile["probe"],*options]
            elif runtime.client=="agy":
                cmd=[profile["window"][0],"acp","--stdio","--disable-telemetry"]
            else:
                raise SystemExit(53)
            announce(cwd=str(cwd), scope=runtime.scope, roots=roots, shell=runtime.host_shell,
                     host=runtime.host, shared=bool(active),provider=runtime.client)
            if active:
                return subprocess.call(["docker","exec","-i","-w",str(cwd),active["name"],*cmd])
            return runtime.start("ask",program=cmd)


def main():
    pool=visible()
    if sys.argv[1:]==["--list"]:
        catalogue(pool)
        return 0
    require(len(sys.argv)==3 and sys.argv[1] in pool,36)
    return transport(pool[sys.argv[1]],Path(sys.argv[2]))


if __name__=="__main__":
    try:
        sys.exit(main())
    except (OSError,StopIteration,KeyError,ValueError,subprocess.SubprocessError):
        sys.exit(30)
