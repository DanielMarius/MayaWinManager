# 0.0.11 verification

- Windows x64 signed candidate built and all three Authenticode signatures verified locally.
- Native regression suite passed 21 groups, including the private-desktop fixtures, three simulated five-turn goals, checkpoint boundaries, persistence, failed turns and limits.
- Two three-turn live Qwen API scenarios completed with goal_update and concrete evidence. A live Manager chat also completed a list goal and saved its status.
- The Manager's /compact command produced checkpoint count 1 while retaining the original transcript. The initial live summary exposed an incorrect goal-status message, which was corrected and rebuilt.
- Visually inspected the final Manager's separated user and agent cards, hover actions and stats, Chat Defaults color controls, and Plugins/Skills import placement.
- Main's existing native regression suite and the two-channel release policy were checked separately. Maya Engine was left running throughout Manager publication.
- The first CI tag build found a stale sidebar navigation fixture. Corrected its expected expanded and collapsed menus, then passed all 20 isolated Broker smoke targets. The failed tag was archived before replacing the unreleased tag.
- Local signing establishes trust on this host. CI packages remain unsigned until distribution signing is available.
