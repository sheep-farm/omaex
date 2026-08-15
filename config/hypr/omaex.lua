-- Add these rules to your Hyprland configuration so omaex opens as a centered
-- floating window with a dedicated keybinding, just like omacalc.
-- For Omarchy, place them in ~/.config/hypr/hyprland.lua and ~/.config/hypr/bindings.lua
-- or include them from a personal apps file loaded by those configs.

o.window("omaex", { float = true })
o.bind("SUPER + X", "Omaex", "omaex")
