# Character design notes

The character and account system is part of [stage 6 of the session plan](SINGLE-PLAYER.md#characters-and-accounts). Detailed design and the order of work within this stage remain open.

- Explore one login with multiple characters per account and a local profile for solo play. Scope selection to the current account and world. Allow switching without signing in again.
- Group characters by faction when applicable, with a separate group for unaffiliated characters. Use a flat list when nobody has a faction. Omit how long a character has existed in the world from this screen. This display decision has no effect on gameplay timers.
- Consider name, appearance, level and location for selection. Keep inventory, skills, faction, reputation and personal quests distinct. Verify ownership across switching and reconnecting.
- Define creation, deletion, respawn and permanent death in hard mode. Decide how committed deaths interact with older snapshots and recovery. Test a replacement character in the same world after the last survivor dies.
- Resolve naming scope, simultaneous control, roster limits and guest ownership before designing storage. Keep credentials and server access rights separate from world snapshots.
