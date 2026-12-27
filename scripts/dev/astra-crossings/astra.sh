#!/bin/bash
# astra.sh PROMPT OUT [IMAGES]: Astra in this worktree, no network, nothing of home or other worktrees
W=/home/marc/Documents/Github/worktrees/gridlock-02-streets; cd $W
OFF=(); for f in hooks apps plugins remote_plugin image_generation browser_use browser_use_external computer_use in_app_browser in_app_chat in_app_local_automation multi_agent goals pets memories tool_suggest shell_snapshot; do OFF+=(--disable $f); done
P=(-c 'default_permissions="room"' -c "permissions.room.filesystem={\":minimal\"=\"read\",\"/home/marc/.nvm/versions/node/v24.21.0/lib/node_modules/@openai\"=\"read\",\"/home/marc/Documents/Github/gridlock-02/citydata\"=\"read\",\":workspace_roots\"={\".\"=\"write\"}}" -c 'permissions.room.network.enabled=false' -c 'model_reasoning_effort="high"')
I=(); for i in $3; do I+=(-i "$i"); done
timeout 5400 codex exec -m gpt-6.3-astra --ephemeral --skip-git-repo-check -c approval_policy=\"never\" --ignore-user-config --ignore-rules "${OFF[@]}" "${P[@]}" "${I[@]}" -C $W -o $2 --json - < $1 > $2.jsonl 2> $2.err
