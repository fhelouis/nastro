-- FCP NASTRO: prova in REAPER. Mette il plugin (VST3 e poi AU) sul segnale di prova (out/in.wav), imposta Drive +6 dB
-- e Wow & Flutter 0 (uscita deterministica), renderizza in WAV 32 bit float e chiude REAPER. Uso: REAPER -newinst -nosplash -new tests/daw/reaper-render.lua
-- Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only
local dir = ({reaper.get_action_context()})[2]:match("^(.*)/")
local src = dir .. "/out/in.wav"
local out = dir .. "/out"
local log = io.open(out .. "/reaper-log.txt", "w")
local function L(s) log:write(s .. "\n"); log:flush() end
local function run(kind, fxname, file)
  reaper.InsertTrackAtIndex(0, true)
  local tr = reaper.GetTrack(0, 0)
  reaper.SetOnlyTrackSelected(tr)
  reaper.SetEditCurPos(0, false, false)
  reaper.InsertMedia(src, 0)
  local fx = reaper.TrackFX_AddByName(tr, fxname, false, -1)
  L(kind .. " fx=" .. fx)
  if fx < 0 then return end
  local n = reaper.TrackFX_GetNumParams(tr, fx)
  L(kind .. " parametri=" .. n)
  local want = { ["Drive"] = 6, ["Wow & Flutter"] = 0 }
  for i = 0, n - 1 do
    local _, name = reaper.TrackFX_GetParamName(tr, fx, i, "")
    local v = want[name]
    if v then
      local _, mn, mx = reaper.TrackFX_GetParamEx(tr, fx, i)
      -- valore normalizzato: si cerca quello che da' il valore voluto (vale anche per i parametri logaritmici)
      local lo, hi = 0, 1
      if v == 0 then reaper.TrackFX_SetParamNormalized(tr, fx, i, 0) else for _ = 1, 40 do
        local mid = (lo + hi) / 2
        reaper.TrackFX_SetParamNormalized(tr, fx, i, mid)
        local _, txt = reaper.TrackFX_GetFormattedParamValue(tr, fx, i, "")
        local x = tonumber((txt:gsub(",", "."):match("[-%d%.]+"))) or 0
        if txt:find("k") then x = x * 1000 end
        if x < v then lo = mid else hi = mid end
      end end
      local _, txt = reaper.TrackFX_GetFormattedParamValue(tr, fx, i, "")
      L(kind .. " " .. name .. " = " .. txt)
    end
  end
  reaper.GetSetProjectInfo_String(0, "RENDER_FILE", out, true)
  reaper.GetSetProjectInfo_String(0, "RENDER_PATTERN", file, true)
  reaper.GetSetProjectInfo(0, "RENDER_SRATE", 48000, true)
  reaper.GetSetProjectInfo(0, "RENDER_CHANNELS", 2, true)
  reaper.GetSetProjectInfo(0, "RENDER_BOUNDSFLAG", 1, true) -- progetto intero
  reaper.GetSetProjectInfo_String(0, "RENDER_FORMAT", "ZXZhdyAAAQ==", true) -- WAV 32 bit float
  reaper.Main_OnCommand(41824, 0) -- render con le impostazioni del progetto
  L(kind .. " render fatto")
  reaper.DeleteTrack(tr)
end
run("VST3", "VST3:FCP NASTRO (FCP Plugins)", "reaper-vst3")
run("AU", "AU:FCP NASTRO (FCP Plugins)", "reaper-au")
L("fine")
log:close()
reaper.Main_SaveProjectEx(0, out .. "/prova.rpp", 0) -- salvato: REAPER esce senza chiedere
reaper.Main_OnCommand(40004, 0) -- esce
