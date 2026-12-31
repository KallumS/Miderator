--[[ Midi Suggester - reading what was imported.

     Pure Lua: no reaper., no ImGui. The notes arrive as plain tables, in
     quarter notes counted from the first bar line at or before the music:

       { pitch = 60, start = 0.0, len = 1.0, vel = 100 }

     and this file decides three things about them. Is it a melody or a chord
     progression? If a melody, what is the line - the one note at a time that
     a chord has to fit? If chords, where does each chord start and stop, and
     what is it called?
]]

local M = {}

-- Notes struck within this many quarter notes of each other are one event.
-- A played chord is never exactly together, and a thirty-second at 120bpm is
-- about the spread of a human strum.
M.ONSET_TOLERANCE = 0.125

-- The share of events that have to be three or more notes before the music
-- is called chords. Low on purpose: a progression with a moving bass line
-- strikes single bass notes between its chords, and is still a progression.
M.CHORD_SHARE = 0.3

-- Or this many notes sounding at once, on average, whenever anything is
-- sounding. That is what catches an arpeggiated progression, which strikes
-- one note at a time but lets them ring into each other.
M.CHORD_DENSITY = 2.5

-- Or, where a part changes how it plays, this share of its bars holding a
-- chord - struck, or broken into single notes - with at least one struck.
-- A tune can outline a chord for a bar, so broken bars alone don't count.
M.MIXED_SHARE = 0.6

local function byStart(a, b)
  if a.start ~= b.start then return a.start < b.start end
  return a.pitch < b.pitch
end

local function sorted(notes)
  local out = {}
  for i, n in ipairs(notes) do out[i] = n end
  table.sort(out, byStart)
  return out
end

-- Groups notes into events: everything struck within ONSET_TOLERANCE of the
-- event's first note. Returns { { start, notes = {...} }, ... } in order.
function M.events(notes)
  local out = {}
  for _, n in ipairs(sorted(notes)) do
    local last = out[#out]
    if last and n.start - last.start <= M.ONSET_TOLERANCE then
      last.notes[#last.notes + 1] = n
    else
      out[#out + 1] = { start = n.start, notes = { n } }
    end
  end
  return out
end

-- Where the music stops, in quarter notes.
function M.finish(notes)
  local e = 0
  for _, n in ipairs(notes) do e = math.max(e, n.start + n.len) end
  return e
end

-- The average number of notes sounding, over the time anything is sounding.
function M.density(notes)
  local edges = {}
  for _, n in ipairs(notes) do
    edges[#edges + 1] = { t = n.start, d = 1 }
    edges[#edges + 1] = { t = n.start + n.len, d = -1 }
  end
  table.sort(edges, function(a, b)
    if a.t ~= b.t then return a.t < b.t end
    return a.d < b.d          -- a note ending lets go before the next begins
  end)
  local sounding, busy, weighted, last = 0, 0, 0, nil
  for _, e in ipairs(edges) do
    if last and sounding > 0 then
      busy = busy + (e.t - last)
      weighted = weighted + (e.t - last) * sounding
    end
    sounding, last = sounding + e.d, e.t
  end
  if busy <= 0 then return 0 end
  return weighted / busy
end

-- The chords a bar of single notes can spell: triads and their sevenths.
local SPELLS = { { 0, 4, 7, 11 }, { 0, 4, 7, 10 }, { 0, 3, 7, 10 }, { 0, 3, 6, 10 },
                 { 0, 3, 6, 9 }, { 0, 4, 8 } }

local function pitchClasses(notes)
  local pcs, count = {}, 0
  for _, n in ipairs(notes) do
    if not pcs[n.pitch % 12] then pcs[n.pitch % 12] = true; count = count + 1 end
  end
  return pcs, count
end

-- Whether the notes struck from `from` up to `to` are one chord, broken: three
-- or more different notes, all of them that chord's.
local function broken(notes, from, to)
  local here = {}
  for _, n in ipairs(notes) do
    if n.start >= from - 1e-6 and n.start < to - 1e-6 then here[#here + 1] = n end
  end
  local pcs, count = pitchClasses(here)
  if count < 3 then return false end
  for root = 0, 11 do
    for _, kind in ipairs(SPELLS) do
      local held = 0
      for _, iv in ipairs(kind) do if pcs[(root + iv) % 12] then held = held + 1 end end
      if held == count then return true end
    end
  end
  return false
end

--[[  The share of the bars with anything struck in them that hold a chord,
      and how many of those are struck chords: half of what is struck is
      chords, or one is held for half the bar. A broken bar may change chord
      half way. ]]
function M.chordBars(events, barBeats)
  local bars, order = {}, {}
  for _, ev in ipairs(events) do
    -- A human hand can be a hair ahead of the bar line.
    local b = math.floor((ev.start + M.ONSET_TOLERANCE / 2) / barBeats)
    if not bars[b] then bars[b] = { events = 0, chordal = 0, held = 0, notes = {} }; order[#order + 1] = b end
    local bar = bars[b]
    bar.events = bar.events + 1
    for _, n in ipairs(ev.notes) do bar.notes[#bar.notes + 1] = n end
    if select(2, pitchClasses(ev.notes)) >= 3 then
      local len = math.huge
      for _, n in ipairs(ev.notes) do len = math.min(len, n.len) end
      bar.chordal, bar.held = bar.chordal + 1, bar.held + len
    end
  end
  local struck, spelled = 0, 0
  for _, b in ipairs(order) do
    local bar, from = bars[b], b * barBeats - M.ONSET_TOLERANCE / 2
    local half, to = from + barBeats / 2, from + barBeats
    if bar.chordal > 0 and (bar.chordal * 2 >= bar.events or bar.held >= barBeats / 2 - M.ONSET_TOLERANCE) then
      struck = struck + 1
    elseif bar.events >= 4 and (broken(bar.notes, from, to)
           or broken(bar.notes, from, half) and broken(bar.notes, half, to)) then
      spelled = spelled + 1
    end
  end
  return (struck + spelled) / #order, struck
end

--[[  "Melody" or "Chords", and the two measurements that decided it, so the
      window can say why. Given the length of a bar, a part that strikes some
      of its chords and breaks others is told from a tune as well. ]]
function M.classify(notes, barBeats)
  if #notes == 0 then return nil, 0, 0 end
  local events, chordal = M.events(notes), 0
  for _, ev in ipairs(events) do
    if select(2, pitchClasses(ev.notes)) >= 3 then chordal = chordal + 1 end
  end
  local share, density = chordal / #events, M.density(notes)
  local kind = (share >= M.CHORD_SHARE or density >= M.CHORD_DENSITY) and "Chords" or "Melody"
  if kind == "Melody" and barBeats then
    local held, struck = M.chordBars(events, barBeats)
    if struck > 0 and held >= M.MIXED_SHARE then kind = "Chords" end
  end
  return kind, share, density
end

--[[  The melody: the top note of each event, held until the next event
      starts or it ends, whichever is sooner. That is what an ear follows,
      and it means a melody imported with the odd double-stop still reads as
      one line. ]]
function M.melodyLine(notes)
  local events, line = M.events(notes), {}
  for i, ev in ipairs(events) do
    local top = ev.notes[1]
    for _, n in ipairs(ev.notes) do if n.pitch > top.pitch then top = n end end
    local len = top.len
    local nxt = events[i + 1]
    if nxt then len = math.min(len, nxt.start - ev.start) end
    line[#line + 1] = { pitch = top.pitch, start = ev.start, len = len, vel = top.vel or 100 }
  end
  return line
end

------------------------------------------------------------------------------
-- Cutting a progression into chords
------------------------------------------------------------------------------

--[[  The chords, each { start, len, pitches, pcs (a set), bass (a pitch),
      name, root (pitch class, or nil where the notes are only an interval) }.
      Where they change is `T.findChords`'s to say: struck, strummed or
      broken, with a tune on top or a bass walking under them, it is the
      chord that explains the stretch. Its pitches are the chord's own notes
      as they are played, lowest of each, and any other note that sounds
      through most of it. Its lowest is what is lowest for most of it, or else what
      it starts on: a walking bass comes from there. ]]
function M.chordSegments(notes, key, T, barBeats)
  local segs = {}
  local found, _, told = T.findChords(notes, barBeats)
  for _, c in ipairs(found) do
    local member, low, much, bass, sounding, first = {}, {}, {}, {}, 0, nil
    for _, iv in ipairs(c.kind) do member[(c.root + iv) % 12] = true end
    local here = {}
    for _, n in ipairs(notes) do
      local len = math.min(c.stop, n.start + n.len) - math.max(c.start, n.start)
      if len > 0 then
        local pc = n.pitch % 12
        here[#here + 1] = n
        low[pc] = math.min(low[pc] or 200, n.pitch)
        much[pc] = (much[pc] or 0) + len * told[n]
      end
    end
    -- Beat by beat: whether anything sounds, and what is lowest.
    for t = c.start, c.stop - 1e-9 do
      local lowest
      for _, n in ipairs(here) do
        if n.start < t + 1 - 1e-6 and n.start + n.len > t + 1e-6 then
          if not lowest or n.pitch < lowest then lowest = n.pitch end
        end
      end
      if lowest then
        sounding = sounding + 1
        first = first or lowest % 12
        bass[lowest % 12] = (bass[lowest % 12] or 0) + 1
      end
    end
    local pitches, under, most = {}, nil, 0
    for pc = 0, 11 do
      if (bass[pc] or 0) > most and member[pc] then under, most = pc, bass[pc] end
    end
    if most * 2 <= sounding then under = member[first] and first or nil end
    for pc = 0, 11 do
      if low[pc] and (member[pc] or much[pc] >= 0.6 * sounding) then
        local p = low[pc]
        if under and pc ~= under then while p < low[under] do p = p + 12 end end
        pitches[#pitches + 1] = p
      end
    end
    table.sort(pitches)
    if #pitches > 0 then
      segs[#segs + 1] = { start = c.start, len = c.stop - c.start, pitches = pitches, found = c.root, kind = c.kind }
    end
  end
  if #segs == 0 then
    local all = {}
    for i, n in ipairs(notes) do all[i] = n.pitch end
    table.sort(all)
    segs[1] = { start = 0, len = M.finish(notes), pitches = all }
  end
  -- Through a rest the chord before is still the harmony; the last lasts to the end.
  for i, s in ipairs(segs) do
    s.len = (segs[i + 1] and segs[i + 1].start or math.max(s.start + s.len, M.finish(notes))) - s.start
    s.pcs, s.bass = {}, s.pitches[1]
    for _, p in ipairs(s.pitches) do s.pcs[p % 12] = true end
  end
  M.nameSegments(segs, key, T)
  return segs
end

--[[  A chord's name from the pitches that make it, by ScaleView Pro's reader.
      A seventh whose third nobody plays is still that seventh: the finder
      says which. And the finder's root is kept where the very same notes
      have two names - except C E G A over C, which is a C6 and not an A
      minor seventh turned over. ]]
function M.nameFound(s, key, T)
  local name, root = T.nameChord(s.pitches, key)
  if not s.kind or not name then return name, root end
  if #s.kind > 3 and name:find("(no3)", 1, true) then
    local more = {}
    for i, p in ipairs(s.pitches) do more[i] = p end
    for _, iv in ipairs(s.kind) do
      local pc = (s.found + iv) % 12
      if (iv == 3 or iv == 4) and not s.pcs[pc] then more[#more + 1] = s.bass + (pc - s.bass) % 12 end
    end
    table.sort(more)
    name, root = T.nameChord(more, key)
  end
  local plain, count, same = {}, 0, true
  for i, iv in ipairs(s.kind) do
    plain[i] = 48 + s.found + iv
    if not s.pcs[(s.found + iv) % 12] then same = false end
  end
  for _ in pairs(s.pcs) do count = count + 1 end
  if root == s.found or not same or count ~= #s.kind then return name, root end
  if #s.kind == 4 and s.kind[2] == 3 and s.kind[3] == 7 and s.kind[4] == 10
     and s.bass % 12 == (s.found + 3) % 12 then return name, root end
  local rooted, r = T.nameChord(plain, key)
  if not r then return name, root end
  if s.bass % 12 ~= s.found then rooted = rooted .. "/" .. T.chordNoteName(key, s.bass % 12) end
  return rooted, r
end

-- Naming depends on the key only for spelling and for settling a genuine
-- draw, so a change of key re-names without re-cutting.
function M.nameSegments(segs, key, T)
  for _, s in ipairs(segs) do
    s.name, s.root = M.nameFound(s, key, T)
  end
end

------------------------------------------------------------------------------
-- All of it at once
------------------------------------------------------------------------------

--[[  Everything the window needs to know about some notes. `kind` may be
      forced ("Melody" or "Chords") when the user has said which it is;
      otherwise it is decided here.

      Returns { kind, share, density, beats, line | chords, firstPc, lastPc,
      keys } where keys is detectKey's ranking, best first. ]]
function M.analyse(notes, barBeats, T, kind)
  local r = { notes = notes, barBeats = barBeats }
  local detected
  detected, r.share, r.density = M.classify(notes, barBeats)
  r.detected = detected
  r.kind = kind or detected
  if not r.kind then return nil end

  -- A whole number of bars, so what gets suggested fills the last one.
  r.beats = math.max(barBeats, math.ceil(M.finish(notes) / barBeats - 1e-6) * barBeats)

  if r.kind == "Melody" then
    r.line = M.melodyLine(notes)
    r.firstPc = r.line[1].pitch % 12
    r.lastPc = r.line[#r.line].pitch % 12
    r.keys = T.detectKey(r.line, r.firstPc, r.lastPc, barBeats)
  else
    -- The key comes first because spelling a chord needs one; the chords
    -- are then cut, and their basses settle a relative major against its
    -- minor the way a melody's last note does.
    local guess = T.detectKey(notes, nil, nil, barBeats)[1]
    local provisional = T.key(guess.root, guess.scale)
    local segs = M.chordSegments(notes, provisional, T, barBeats)
    r.firstPc = segs[1].bass % 12
    r.lastPc = segs[#segs].bass % 12
    r.keys = T.detectKey(notes, r.firstPc, r.lastPc, barBeats)
    r.chords = segs
    M.nameSegments(segs, T.key(r.keys[1].root, r.keys[1].scale), T)
  end
  return r
end

return M
