
local PG = require "pipelines.graphics"
-- local formats = require "formats"

local pg = PG:new()
pg:setPathForFragShader("Hello")

print(pg.frag)
