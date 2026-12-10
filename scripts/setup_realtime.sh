#!/usr/bin/env bash
# Lets a user run the SDK control loop at SCHED_FIFO 90 with its memory locked:
#   sudo scripts/setup_realtime.sh [user]   adds the user to the realtime group and sets its limits
#   scripts/setup_realtime.sh --check       checks the current session, after logging in again
# The limits apply from the next login, so log out and back in (or reboot) between the two.
set -euo pipefail

readonly group=realtime
readonly limits_file=/etc/security/limits.d/99-realtime.conf
# The control loop's SCHED_FIFO priority
readonly priority=90
# Locked memory one hand needs is about 1.1 MB, two hands about 1.7 MB
readonly memlock_min_kb=2048

usage() {
  sed -n '2,5s/^# \{0,1\}//p' "$0"
}

check() {
  local failed=0 rtprio memlock

  if id -nG | tr ' ' '\n' | grep -qx "$group"; then
    echo "OK    this session is in the $group group"
  elif id -nG "$(id -un)" | tr ' ' '\n' | grep -qx "$group"; then
    echo "FAIL  $(id -un) is in the $group group, but this session started before that: log out and back in"
    failed=1
  else
    echo "FAIL  $(id -un) is not in the $group group: run sudo $0"
    failed=1
  fi

  rtprio=$(ulimit -r)
  if [[ $rtprio == unlimited || $rtprio -ge $priority ]]; then
    echo "OK    rtprio limit $rtprio"
  else
    echo "FAIL  rtprio limit $rtprio, needs $priority or more"
    failed=1
  fi

  memlock=$(ulimit -l)
  if [[ $memlock == unlimited || $memlock -ge $memlock_min_kb ]]; then
    echo "OK    memlock limit $memlock"
  else
    echo "FAIL  memlock limit $memlock KB, needs $memlock_min_kb KB or more"
    failed=1
  fi

  # What the SDK does at connect(), so this is the result that counts
  if chrt -f "$priority" true 2>/dev/null; then
    echo "OK    a process can take SCHED_FIFO $priority"
  else
    echo "FAIL  a process cannot take SCHED_FIFO $priority"
    failed=1
  fi

  if [[ $failed -eq 0 ]]; then
    echo "Ready: the SDK control loop will run at SCHED_FIFO $priority"
  fi
  return "$failed"
}

setup() {
  local user=$1

  if [[ $EUID -ne 0 ]]; then
    echo "Run with sudo: sudo $0 [user]" >&2
    exit 1
  fi
  if [[ -z $user || $user == root ]]; then
    echo "Name the user who runs the SDK: sudo $0 <user>" >&2
    exit 1
  fi
  if ! id "$user" >/dev/null 2>&1; then
    echo "No such user: $user" >&2
    exit 1
  fi

  if getent group "$group" >/dev/null; then
    echo "group $group exists"
  else
    groupadd -r "$group"
    echo "group $group created"
  fi

  if id -nG "$user" | tr ' ' '\n' | grep -qx "$group"; then
    echo "$user is already in $group"
  else
    usermod -aG "$group" "$user"
    echo "$user added to $group"
  fi

  printf '@%s   -   rtprio      99\n@%s   -   memlock     unlimited\n' "$group" "$group" > "$limits_file"
  echo "$limits_file written"

  echo
  echo "Log out and back in (or reboot), then check as $user:"
  echo "  $0 --check"
}

case ${1:-} in
  -h | --help) usage ;;
  --check) check ;;
  *) setup "${1:-${SUDO_USER:-}}" ;;
esac
