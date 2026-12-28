# Contributing

Bug reports are the biggest help. Please use the forms.

## Never add

- ROMs, BIOS files, or anything taken from a game: pictures, sound, maps, tables, text, program code
- translated code, or programs and objects made from it
- your own paths, names or keys

A place in a game's memory or program as a number is fine. The bytes that lie there are not.

## Changes to the code

- Keep the original game first. A new feature has a setting, and when it is off, nothing changes.
- The wide picture never changes when or where enemies appear. Nothing you can shoot is drawn where a shot can't hit it.
- Try your change in each game that shares the code, at 4:3 and at 16:9 or 16:10. Say in the pull request what you tried
  and what you didn't.
- Look at how the code around yours is written and do the same. In `lib/`, keep to the other project's style and change as
  little as you can.
- Whole words as names, one statement on a line, at most 120 columns. Comments say why, in plain English.
- Text the player sees is short and plain, and says what a setting does.

By sending a change you agree that it is published under the licence of the file it is in, GPL-3.0 for our own code.
