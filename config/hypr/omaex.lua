-- Add these rules to your Hyprland configuration so omaex opens as a centered
-- floating window with a dedicated keybinding, just like omacalc.
-- For Omarchy, place them in ~/.config/hypr/hyprland.lua and ~/.config/hypr/bindings.lua
-- or include them from a personal apps file loaded by those configs.

-- 780 x 180 keeps the 520 x 120 design ratio (13:3) scaled up 1.5x.
o.window("omaex", { float = true, center = true, size = { 780, 180 } })
o.bind("SUPER + X", "Omaex", "omaex")
