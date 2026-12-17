# Rules for agents working on this project

Start with `todo.md` (plan, decisions, known quirks) and `README.md` (build, controls, art).

## Testing on the Retroid
- **After every test on the Retroid, switch its screen off**, also when the test failed or was interrupted:
  `C:\Android\sdk\platform-tools\adb.exe shell input keyevent KEYCODE_SLEEP`
  In scripts, put it into a `trap ... EXIT` (or `finally`), so that it also runs after an error.
  Use `KEYCODE_SLEEP`, not `KEYCODE_POWER`: the power key toggles and could switch the screen on.
- Check that it worked: `adb shell dumpsys power` must show `mWakefulness=Asleep` (or `Dozing`).
