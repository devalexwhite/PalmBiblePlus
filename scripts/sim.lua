-- PumpkinOS configuration for Palm Bible+ (Palm OS 5)

function cleanup_callback()
  if pumpkin then
    pumpkin.finish()
  end
end

pit.cleanup(cleanup_callback)

fullrefresh = (pit.getenv("PALM_BIBLE_FULLREFRESH") == "1")
abgr = false

lib = pit.loadlib("liblsdl3")
if not lib then
  lib = pit.loadlib("liblsdl2")
end

if not lib and pit.getenv("WAYLAND_DISPLAY") then
  lib = pit.loadlib("libwwayland")
end

if not lib and pit.getenv("DISPLAY") then
  lib = pit.loadlib("libwxcb")
end

if not lib then
  print("could not load a display lib")
  pit.finish(0)
  return
end

local vfs_dir = pit.getenv("PALM_BIBLE_VFS_DIR") or "./vfs/"
pit.mount(vfs_dir, "/")

pumpkin = pit.loadlib("libos")
pumpkin.init()

local launcher_app = pit.getenv("PALM_BIBLE_LAUNCHER") or "PalmBible+"
local sim_mode = tonumber(pit.getenv("PALM_BIBLE_SIM_MODE") or "1")
local sim_scale = tonumber(pit.getenv("PALM_BIBLE_SIM_SCALE") or "2")
local sim_w = tonumber(pit.getenv("PALM_BIBLE_SIM_W") or "320")
local sim_h = tonumber(pit.getenv("PALM_BIBLE_SIM_H") or "320")
local sim_dia = (pit.getenv("PALM_BIBLE_SIM_DIA") == "1")
local logscr_id = pit.getenv("PALM_BIBLE_LOGSCR")

local opts = {
  mode        = sim_mode,
  density     = 144,
  width       = sim_w,
  height      = sim_h,
  xfactor     = sim_scale,
  yfactor     = sim_scale,
  abgr        = abgr,
  fullrefresh = fullrefresh,
  depth       = 16,
  hdepth      = lib.hdepth,
  launcher    = launcher_app,
  dia         = sim_dia
}

if logscr_id and #logscr_id == 4 then
  opts.logscr = logscr_id
end

pumpkin.start(opts)
