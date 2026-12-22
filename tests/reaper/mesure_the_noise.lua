-- Mesure The Noise : charge The Noise dans un onglet de projet a part, lui envoie "Son de test.wav"
-- avec 43 reglages differents et enregistre chaque resultat dans le dossier "Resultats".
-- Termine par 6 prises de Noize, pour verifier la version installee.
-- Ne touche a aucun projet ouvert. Relance apres un arret : reprend la ou il en etait.

local r = reaper
local LONGUEUR = 30          -- secondes
local ATTENDU = LONGUEUR * 48000 * 6 -- octets : 48 kHz, stereo, 24 bits
local TITRE = "Mesure The Noise"

local _, moi = r.get_action_context()
local dossier = moi:match("^(.*)[/\\]")
local sep = package.config:sub(1, 1)
local son = dossier .. sep .. "Son de test.wav"
local sortie = dossier .. sep .. "Resultats"

-- { nom, octave (0/1/2), Panic, Chaos, Speed }
local prises = {}
local function add(oct, p, c, s)
  prises[#prises + 1] = { plug = "The Noise", oct = oct, p = p, c = c, s = s,
    nom = string.format("N_o%d_p%03.0f_c%03.0f_s%03.0f", oct, p * 100, c * 100, s * 100) }
end
add(0, 0, 0, 0) add(1, 0, 0, 0) add(2, 0, 0, 0) add(1, 0, .2, 0) add(1, 0, 1, 0)
for _, s in ipairs { .25, .5, .65, .8, .9, 1 } do for _, c in ipairs { 0, .2, .5 } do add(1, 0, c, s) end end
for _, s in ipairs { .5, .8, 1 } do for _, c in ipairs { 0, .3 } do add(2, 0, c, s) end end
for _, p in ipairs { .3, .6, .8, 1 } do for _, c in ipairs { 0, .5 } do add(1, p, c, 0) end end
add(2, .8, .5, 0) add(2, 1, .5, 0)
add(1, .5, .5, .5) add(1, .8, .3, .8) add(1, .8, 1, 0) add(1, 1, 1, 1)
for _, v in ipairs { { 1, 0, 0, 0 }, { 1, 0, .2, .8 }, { 1, 0, 0, .9 }, { 1, .8, .5, 0 }, { 1, 1, 0, 0 }, { 2, 0, .3, .8 } } do
  add(table.unpack(v))
  local t = prises[#prises]; t.plug = "Noize"; t.nom = "Z" .. t.nom:sub(2)
end

local noms = { ["The Noise"] = { "VST3:The Noise (Tallon Electric)", "VST3:The Noise" },
               ["Noize"] = { "VST3:Noize (Nine Hands DSP)", "VST3:Noize" } }

local function taille(f)
  local h = io.open(f, "rb"); if not h then return 0 end
  local n = h:seek("end"); h:close(); return n
end

local function silencieux(f)
  local h = io.open(f, "rb"); if not h then return true end
  h:seek("set", 6 * 48000 * 6); local d = h:read(6000) or ""; h:close()
  return not d:find("[^\0\255]")
end

local proj, piste, fx, plug, params, journal
local i, faits, sautes, fini = 1, 0, 0, false

local function note(t) journal:write(t, "\n"); journal:flush() end

local function fermer()
  if fini then return end
  fini = true
  if journal then journal:close() end
  if proj and r.ValidatePtr(proj, "ReaProject*") then
    r.SelectProjectInstance(proj)
    -- enregistre l'onglet de mesure pour que REAPER le ferme sans poser de question
    r.Main_SaveProjectEx(proj, sortie .. sep .. "Mesure The Noise.rpp", 8)
    r.Main_OnCommand(40860, 0)
  end
end

local function arret(msg) fermer(); r.MB(msg, TITRE, 0) end

local function charger(nom)
  while r.TrackFX_GetCount(piste) > 0 do r.TrackFX_Delete(piste, 0) end
  fx = -1
  for _, n in ipairs(noms[nom]) do
    fx = r.TrackFX_AddByName(piste, n, false, -1)
    if fx >= 0 then break end
  end
  if fx < 0 then return false end
  r.TrackFX_Show(piste, fx, 2)
  plug, params = nom, {}
  note("== " .. nom)
  for k = 0, r.TrackFX_GetNumParams(piste, fx) - 1 do
    local _, pn = r.TrackFX_GetParamName(piste, fx, k, "")
    local _, tx = r.TrackFX_GetFormattedParamValue(piste, fx, k, "")
    local cle = pn:lower()
    if params[cle] == nil then params[cle] = k end
    if cle:find("^%+1") and not params.o1 then params.o1 = k end
    if cle:find("^%+2") and not params.o2 then params.o2 = k end
    note(string.format("%d\t%s\t%.6f\t%s", k, pn, r.TrackFX_GetParamNormalized(piste, fx, k), tx))
  end
  params["input gain"] = params["input gain"] or params["input"]
  params["output gain"] = params["output gain"] or params["output"]
  for _, c in ipairs { "o1", "o2", "panic", "chaos", "speed", "blend", "gate", "input gain", "output gain" } do
    if not params[c] then return false, c end
  end
  return true
end

local function regler(t)
  local v = { { "o1", t.oct == 1 and 1 or 0 }, { "o2", t.oct == 2 and 1 or 0 }, { "panic", t.p }, { "chaos", t.c },
    { "speed", t.s }, { "blend", 1 }, { "gate", 0 }, { "input gain", .5 }, { "output gain", .5 } }
  local l = {}
  for _, e in ipairs(v) do r.TrackFX_SetParamNormalized(piste, fx, params[e[1]], e[2]) end
  for _, e in ipairs(v) do
    local lu = r.TrackFX_GetParamNormalized(piste, fx, params[e[1]])
    l[#l + 1] = string.format("%s=%.4f", e[1], lu)
  end
  note(t.nom .. "\t" .. table.concat(l, "\t"))
end

local function boucle()
  local t = prises[i]
  if not t then
    fermer()
    local m = string.format("Termine : %d enregistrements dans\n%s", faits, sortie)
    if sautes > 0 then m = m .. string.format("\n\n%d prises de Noize sautees (plugin introuvable).", sautes) end
    r.MB(m .. "\n\nTu peux le dire a Claude.", TITRE, 0)
    return
  end
  if not r.ValidatePtr(proj, "ReaProject*") then proj = nil; return arret("L'onglet de mesure a ete ferme. Relance le script pour reprendre.") end
  if r.EnumProjects(-1) ~= proj then r.SelectProjectInstance(proj) end
  local f = sortie .. sep .. t.nom .. ".wav"
  if taille(f) >= ATTENDU then i = i + 1; faits = faits + 1; return r.defer(boucle) end

  if plug ~= t.plug then
    local ok, manque = charger(t.plug)
    if not ok then
      if t.plug == "Noize" then plug = nil; i = i + 1; sautes = sautes + 1; return r.defer(boucle) end
      return arret(manque and ("Reglage introuvable dans The Noise : " .. manque) or
        "REAPER n'arrive pas a charger The Noise en VST3.\nVerifie qu'il apparait dans la liste des effets.")
    end
  end
  regler(t)
  os.remove(f)
  r.GetSetProjectInfo_String(proj, "RENDER_PATTERN", t.nom, true)
  r.Main_OnCommandEx(42230, 0, proj)
  if taille(f) < ATTENDU then
    os.remove(f)
    return arret("Arret a la prise " .. i .. " sur " .. #prises .. ".\nRelance le script pour reprendre la suite.")
  end
  if silencieux(f) then
    os.remove(f)
    return arret(t.plug .. " ne sort aucun son (prise " .. t.nom .. ").\nVerifie qu'il fonctionne normalement dans REAPER, puis relance le script.")
  end
  faits = faits + 1; i = i + 1
  r.defer(boucle)
end

local function protege(fn)
  local ok, e = xpcall(fn, debug.traceback)
  if not ok then arret("Erreur du script :\n" .. tostring(e)) end
end
local vraie = boucle
boucle = function() protege(vraie) end

protege(function()
  if taille(son) == 0 then fini = true; r.MB("\"Son de test.wav\" doit rester dans le meme dossier que le script.", TITRE, 0); return end
  if r.MB(#prises .. " enregistrements vont se faire tout seuls dans un nouvel onglet.\nTes projets ouverts ne sont pas touches.\n\nOn y va ?", TITRE, 1) ~= 1 then fini = true; return end
  r.RecursiveCreateDirectory(sortie, 0)
  journal = assert(io.open(sortie .. sep .. "reglages.txt", "a"))
  note("#### " .. os.date("%Y-%m-%d %H:%M:%S") .. "  REAPER " .. r.GetAppVersion())
  if r.GetPlayState() ~= 0 then r.OnStopButton() end
  local avant = r.EnumProjects(-1)
  r.Main_OnCommand(41929, 0) -- nouvel onglet, sans modele
  local nouveau = r.EnumProjects(-1)
  if nouveau == avant then return arret("REAPER n'a pas ouvert de nouvel onglet : rien n'a ete modifie.") end
  proj = nouveau

  local function S(k, v) r.GetSetProjectInfo(proj, k, v, true) end
  S("PROJECT_SRATE", 48000) S("PROJECT_SRATE_USE", 1)
  r.InsertTrackAtIndex(0, false)
  piste = r.GetTrack(proj, 0)
  r.SetMediaTrackInfo_Value(piste, "D_VOL", 1)
  r.SetMediaTrackInfo_Value(piste, "D_PAN", 0)
  r.SetMediaTrackInfo_Value(piste, "D_PANLAW", 1)
  local obj = r.AddMediaItemToTrack(piste)
  local prise = r.AddTakeToMediaItem(obj)
  r.SetMediaItemTake_Source(prise, r.PCM_Source_CreateFromFile(son))
  for k, v in pairs { D_POSITION = 0, D_LENGTH = LONGUEUR, D_VOL = 1, B_LOOPSRC = 0, D_FADEINLEN = 0, D_FADEOUTLEN = 0,
    D_FADEINLEN_AUTO = -1, D_FADEOUTLEN_AUTO = -1 } do r.SetMediaItemInfo_Value(obj, k, v) end
  r.UpdateItemInProject(obj)

  r.GetSetProjectInfo_String(proj, "RENDER_FILE", sortie, true)
  r.GetSetProjectInfo_String(proj, "RENDER_FORMAT", "ZXZhdxgAAQ==", true) -- WAV 24 bits
  r.GetSetProjectInfo_String(proj, "RENDER_FORMAT2", "", true)
  S("RENDER_SETTINGS", 0) S("RENDER_BOUNDSFLAG", 0) S("RENDER_STARTPOS", 0) S("RENDER_ENDPOS", LONGUEUR)
  S("RENDER_SRATE", 48000) S("RENDER_CHANNELS", 2) S("RENDER_TAILFLAG", 0) S("RENDER_ADDTOPROJ", 0)
  S("RENDER_DITHER", 0) S("RENDER_NORMALIZE", 0)
  if r.APIExists("SNM_SetIntConfigVar") then r.SNM_SetIntConfigVar("projrenderlimit", 0) end -- vitesse maximale
  r.atexit(fermer)
  r.defer(boucle)
end)
