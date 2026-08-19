# Portalogic Station - Raspberry PI

## IMPORTANT
- Autostart in Raspberry PI devices can be accessed in `/etc/xdg/lxsession/LXDE-pi/autostart`
  - Ex. Add `@/home/elemech/Documents/pal/shell/pal_start.sh` to auto-run the `pal_start.sh` script on startup

## Notes

- C++ Defines are set in `.vscode/c_cpp_properties.json` for the VS intellisense
- Orders table column Spare 10 is used for `AccessCodeID` in stored procedure `InsertWaterWithAccessCode`

## Replace Helpers
 
- replace only in `Portalogic` class files
  - back_end/src/main.cpp, back_end/src/events.cpp, back_end/src/events_error.cpp, back_end/src/events_sequence.cpp, back_end/src/events_other.cpp
