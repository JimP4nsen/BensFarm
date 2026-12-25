# Playtest: half an hour without help

The question: does somebody who has never seen the game find the bag, the roll, the heavy attack and the anvil?
A save from the Retroid (day 39) had four unspent skill points and a scythe at +0, so none of this is certain.

## Before
- Keep the player's own save: copy `farm.save` away first (Retroid: `adb exec-out run-as org.bensfarm.game cat files/farm.save > farm.save`).
- Use a debug build and "Start a new game". Delete an old `playtest.log`, or note the time.
- Say only: "This is Ben. Play as long as you like, and say aloud what you are thinking."

## While they play
Do not point, explain or answer "what does this do?"; ask back "what do you think?". Help only after five minutes stuck, and
write down where. Note the time for each:

| What | Found without help? | Notes |
|---|---|---|
| Plants, waters and harvests | | |
| Meets Grete, Iwan, Lo and Marta | | |
| Rolls on purpose, not only when told | | |
| Uses the heavy attack on purpose | | |
| Opens the bag, by the button or the pause menu | | |
| Spends the first skill point | | |
| Uses the anvil, and can say what +1 did | | |
| First defeat: knows what hit them | | |
| Stops: why, and what did they want to do next? | | |

## Afterwards
Ask: What was the best moment? When were you lost? What would you do tomorrow in the game? What is the bag for?

Debug builds write the times down too, only on the device: `user://playtest.log`
(Windows: `%APPDATA%\Godot\app_userdata\Bens Farm`; Retroid: `adb exec-out run-as org.bensfarm.game cat files/playtest.log`).
It has the first roll, heavy attack, bag and skill tree, every run and defeat, and what Ben had each morning.
Look at it for skill points that stay free, and coins and ore that pile up.
