local k = require "types.keys"
local c = require "checker.types"

local function checkKeyIndex(index)
	if not (index <= k.KEY.MAX_INDEX_KEYS and index >= k.KEY.MIN_INDEX_KEYS) then
		error("this index isn't key, index: " .. index, 2)
	end
end

return {
	set_width = function(width_px)
		c.is_number(width_px)
		_G.p_w_set_w(_G.__w__, width_px)
	end,

	set_height = function(height_px)
		c.is_number(height_px)
		_G.p_w_set_h(_G.__w__, height_px)
	end,

	set_titel = function(title_str)
		c.is_string(title_str)
		_G.p_w_set_t(_G.__w__, title_str)
	end,

	set_icon = function(path_to_image)
		c.is_string(path_to_image)
		_G.p_w_set_i(_G.__w__, path_to_image)
	end,

	event = {
		get_state_key = function(key)
			c.is_number(key)
			checkKeyIndex(key)
			return _G.p_w_e_s_k(_G.__w__, key)
		end,

		get_down_key = function(key)
			c.is_number(key)
			checkKeyIndex(key)
			return _G.p_w_e_d_k(_G.__w__, key)
		end,

		get_up_key = function(key)
			c.is_number(key)
			checkKeyIndex(key)
			return _G.p_w_e_u_k(_G.__w__, key)
		end,

		get_state_mouse_btn = function(key)
			c.is_number(key)
			checkKeyIndex(key)
			return _G.p_w_e_s_m_k(_G.__w__, key)
		end,

		get_up_mouse_btn = function(key)
			c.is_number(key)
			checkKeyIndex(key)
			return _G.p_w_e_u_m_k(_G.__w__, key)
		end,

		get_down_mouse_btn = function(key)
			c.is_number(key)
			checkKeyIndex(key)
			return _G.p_w_e_d_m_k(_G.__w__, key)
		end
	}
}
