-- FCP NASTRO: apre in REAPER due tracce con il segnale di prova (out/in.wav): la prima stereo con NASTRO VST3 (finestra aperta),
-- la seconda 5.1 con NASTRO AU (finestra aperta dopo, sopra la prima); poi suona in loop per vedere meter, VU e SCOPE.
-- Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only
local dir = ({reaper.get_action_context()})[2]:match("^(.*)/")
local src = dir .. "/out/in.wav"  -- segnale di prova (wavtool.py genera)
local function track(i, nch, fxname)
  reaper.InsertTrackAtIndex(i, true)
  local tr = reaper.GetTrack(0, i)
  reaper.SetMediaTrackInfo_Value(tr, "I_NCHAN", nch)
  reaper.SetOnlyTrackSelected(tr)
  reaper.SetEditCurPos(0, false, false)
  reaper.InsertMedia(src, 0)
  return tr, reaper.TrackFX_AddByName(tr, fxname, false, -1)
end
local t1, a = track(0, 2, "VST3:FCP NASTRO (FCP Plugins)")
local t2, b = track(1, 6, "AU:FCP NASTRO (FCP Plugins)")
reaper.SetMediaTrackInfo_Value(t2, "B_MUTE", 1)  -- si sente solo la prima
reaper.TrackFX_Show(t2, b, 3)
reaper.TrackFX_Show(t1, a, 3)
reaper.GetSet_LoopTimeRange(true, true, 0, 8, false)
reaper.GetSetRepeat(1)
reaper.SetEditCurPos(0, false, false)
reaper.OnPlayButton()
