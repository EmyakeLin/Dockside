#!/bin/bash
# Transport adapter for the existing worktree-lab deployment. All arguments are data.
set -euo pipefail
cd /opt/worktree-lab
export LANG=C.UTF-8
set -a
source ./paths.env
PROXY_IP=${PROXY_IP:-$(ip -4 route show default dev eth0 | awk 'NR==1{print $3}')}
set +a
[[ "$PROXY_IP" =~ ^[0-9]+\.[0-9]+\.[0-9]+\.[0-9]+$ && "$PROXY_PORT" =~ ^[0-9]{1,5}$ ]] || exit 35
for i in {1..25}; do docker info >/dev/null 2>&1 && break; sleep .32; done
docker info >/dev/null 2>&1 || exit 30
action=${1:-none}
project=worktree-lab
guard(){ [[ "$1" =~ ^agent-(ui|api|review)-bz-(ui|api|review|[0-9a-f]{12})-[0-9a-f]{10}$ ]] && [[ $(docker inspect -f '{{index .Config.Labels "io.bozhou.kind"}}' "$1" 2>/dev/null) =~ ^(window|hold|login)$ ]]; }
case "$action" in
 snapshot)
  printf 'READY|%s|%s\n' "$PROXY_PORT" "$(docker version --format '{{.Server.Version}}')"
  mapfile -t ids < <(docker ps -q --filter "label=com.docker.compose.project=$project")
  ((${#ids[@]})) || exit 0
  docker inspect --format '{{.Name}}|{{.Id}}|{{.State.Pid}}|{{.HostConfig.Memory}}|{{.State.StartedAt}}|{{.Config.Image}}|{{index .Config.Labels "io.bozhou.kind"}}|{{index .Config.Labels "io.bozhou.account"}}|{{with index .State "Health"}}{{.Status}}{{end}}' "${ids[@]}" 2>/dev/null | while IFS='|' read -r name cid pid limit started image role account health; do
    cg=$(awk -F: '$1=="0"{print $3}' "/proc/$pid/cgroup" 2>/dev/null || :)
    bytes=0
    if [[ "$cg" == /* && "$cg" != "/" && -r "/sys/fs/cgroup$cg/memory.current" ]]; then
      current=$(cat "/sys/fs/cgroup$cg/memory.current" 2>/dev/null || echo 0)
      cache=$(awk '$1=="inactive_file"{print $2}' "/sys/fs/cgroup$cg/memory.stat" 2>/dev/null || echo 0)
      bytes=$((current>cache?current-cache:0))
    fi
    printf 'ROW|%s|%s|%s|%s|%s|%s|%s|%s\n' "${name#/}" "$bytes" "$limit" "$started" "$image" "$role" "$account" "$health"
  done || :
  exit 0 ;;
 stop) guard "$2" || exit 37; docker stop --timeout 7 "$2" >/dev/null; ./lab.sh stop; exit ;;
 cleanup) exec ./lab.sh stop ;;
 check) exec ./lab.sh proxy-status ;;
 proxy) exec ./lab.sh proxy ;;
 attach)
   guard "$2" || exit 37
   [[ $(docker inspect -f '{{index .Config.Labels "io.bozhou.kind"}}' "$2") == hold ]] || exit 37
   shift 1
   ;;
esac
if [[ "$action" == attach ]]; then
  name=$1; guard "$name" || exit 37
  [[ $(docker inspect -f '{{index .Config.Labels "io.bozhou.kind"}}' "$name") == hold ]] || exit 37
  kind=$(docker inspect -f '{{index .Config.Labels "io.bozhou.provider"}}' "$name")
  access=$(docker inspect -f '{{index .Config.Labels "io.bozhou.access"}}' "$name")
else
  case "$action" in window|hold|login|probe|logout|smoke) ;; *) exit 36;; esac
  account=$2; kind=$3; lane=$4; ram=$5; access=$6; dir=$7; nonce=$8
  [[ "$account" =~ ^(ui|api|review|[0-9a-f]{12})$ && "$nonce" =~ ^[0-9a-f]{10}$ && "$kind" =~ ^(codex|agy)$ && "$lane" =~ ^(ui|api|review)$ ]] || exit 36
  [[ "$ram" =~ ^(384|512|640|768|896)$ && "$access" =~ ^(all|project|read)$ ]] || exit 36
  [[ "$account" != api || "$kind" == agy ]] || exit 36
  [[ "$account" != ui && "$account" != review || "$kind" == codex ]] || exit 36
  name="agent-$lane-bz-$account-$nonce"
fi
tool=(codex --no-daemon --sandbox workspace-write)
if [[ "$access" == all ]]; then tool+=(--add-dir /mnt/c --add-dir /mnt/d --add-dir /mnt/e); fi
if [[ "$access" == read ]]; then tool=(codex --no-daemon --sandbox read-only); fi
if [[ "$kind" == agy ]]; then tool=(agy --no-server); fi
colors=(-e TERM=xterm-256color -e COLORTERM=truecolor -e CLICOLOR=1)
if [[ "$action" == attach ]]; then exec docker exec -it "${colors[@]}" "$name" "${tool[@]}"; fi
if [[ "$action" =~ ^(login|probe|logout)$ ]]; then dir=/mnt/e/Agents/Files; access=read; ram=640; fi
[[ "$dir" =~ ^/mnt/[cde](/|$) && "$dir" != *","* && "$dir" != *$'\n'* && "$dir" != *'"'* && -d "$dir" ]] || exit 33
resolved=$(realpath -e -- "$dir")
[[ "$resolved" =~ ^/mnt/[cde](/|$) && "$resolved" != *","* && "$resolved" != *'"'* ]] || exit 33
volume="worktree-lab_home-$account"
if [[ "$account" =~ ^(ui|api|review)$ ]]; then docker volume inspect "$volume" >/dev/null || exit 39; fi
args=(--rm --init --pull never --name "$name" --user 1000:1000 --read-only --cap-drop ALL --security-opt no-new-privileges --memory "${ram}m" --memory-swap "${ram}m" --pids-limit 512 --tmpfs /tmp:rw,mode=1777,size=384m --log-driver none
--label com.docker.compose.project=worktree-lab --label "com.docker.compose.service=$lane" --label com.docker.compose.oneoff=True --label "io.bozhou.kind=$action" --label "io.bozhou.account=$account" --label "io.bozhou.provider=$kind" --label "io.bozhou.access=$access"
--network "container:worktree-lab-net-$lane-1" --mount "type=volume,src=$volume,dst=/home/node" --mount "type=bind,src=$PWD/resolv.conf,dst=/etc/resolv.conf,readonly" --workdir /workspace
-e HOME=/home/node -e LANG=C.UTF-8)
case "$action" in
  window|hold|login) args+=("${colors[@]}") ;;
  *) args+=(-e TERM=xterm-256color) ;;
esac
ro=
if [[ "$access" == read ]]; then ro=,readonly; fi
args+=(--mount "type=bind,src=$resolved,dst=/workspace$ro")
if [[ "$access" == all ]]; then
  [[ "$FIXED_DISKS_RW" == CDE ]] || exit 36
  for d in c d e; do mountpoint -q "/mnt/$d" || exit 33; args+=(--mount "type=bind,src=/mnt/$d,dst=/mnt/$d"); done
fi
image=worktree-worker:2
if [[ "$kind" == codex ]]; then image=worktree-worker:3; args+=(--security-opt "seccomp=$PWD/codex-seccomp.json"); fi
relay=
keep=0
finish(){
  trap - EXIT HUP TERM INT
  if [[ -n "$relay" ]]; then kill -TERM "$relay" 2>/dev/null || :; fi
  if (( !keep )); then if docker inspect "$name" >/dev/null 2>&1; then docker stop --timeout 3 "$name" >/dev/null 2>&1 || :; fi; fi
  exec 7>&- 8>&- 9>&-
  ./lab.sh stop >/dev/null 2>&1 || :
}
install -d -m 0700 /run/agents-local
exec 9>>/run/agents-local/transition
flock -x 9
exec 7>>/run/agents-local/gateway 8>>"/run/agents-local/net-$lane"
flock -s 7; flock -s 8
trap finish EXIT
trap 'exit 130' HUP TERM
docker compose -f compose.yaml up -d --wait --wait-timeout 50 "net-$lane" >/dev/null 2>&1 || exit 32
flock -u 9
case "$action" in
 hold) docker run -d "${args[@]}" "$image" sleep infinity >/dev/null; keep=1 ;;
 window) docker run -it "${args[@]}" "$image" "${tool[@]}" ;;
 smoke) docker run "${args[@]}" "$image" sh -ec 'test "$(id -u)" = 1000; test ! -S /var/run/docker.sock; ip route | grep "default dev agent0"; cat /sys/fs/cgroup/memory.max; test -d /workspace; test ! -d /mnt/c' ;;
 probe)
   if [[ "$kind" == agy ]]; then docker run "${args[@]}" "$image" sh -ec 'timeout 25 agy login --status >/dev/null 2>&1 || { rc=$?; if [ "$rc" = 1 ]; then exit 41; fi; exit 42; }; exec timeout 50 agy usage --json'
   else docker run -i "${args[@]}" "$image" sh -ec 'codex login status >/dev/null 2>&1 || exit 41; exec timeout 55 codex app-server --stdio'
   fi ;;
 logout) [[ "$kind" == codex ]] || exit 36; docker run "${args[@]}" "$image" codex logout ;;
 login)
  if [[ "$kind" == agy ]]; then docker run -it "${args[@]}" "$image" agy login --no-browser; exit; fi
  docker run -d "${args[@]}" "$image" sleep infinity >/dev/null
  if docker exec "$name" codex login status >/dev/null 2>&1; then echo '已登录。'; exit; fi
  if [[ -n $(ss -H -lnt 'sport = :1455') || -n $(docker exec "$name" ss -H -lnt 'sport = :1455') ]]; then echo '请先完成另一个浏览器登录。'; sleep 4; exit 43; fi
  pid=$(docker inspect -f '{{.State.Pid}}' "$name")
  timeout --foreground -k 3 12m systemd-socket-activate -l 127.0.0.1:1455 -- /usr/bin/nsenter --target "$pid" --net --no-fork -- /usr/bin/setpriv --reuid=nobody --regid=nogroup --clear-groups --no-new-privs /usr/lib/systemd/systemd-socket-proxyd 127.0.0.1:1455 >/dev/null 2>&1 &
  relay=$!
  sleep .4; kill -0 "$relay" 2>/dev/null || exit 43
  echo '在本机浏览器打开下面的链接。完成授权前请保持此窗口打开。'
  docker exec -it "$name" codex login ;;
esac
