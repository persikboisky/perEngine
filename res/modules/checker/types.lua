return {
	is_nil = function(value, index_error)
		if type(value) ~= "nil" then
			error("argument isn't nil", index_error or 2)
		end
	end,

	is_boolean = function(value, index_error)
		if type(value) ~= "boolean" then
			error("argument isn't boolean", index_error or 2)
		end
	end,

	is_number = function(value, index_error)
		if type(value) ~= "number" then
			error("argument isn't number", index_error or 2)
		end
	end,

	is_string = function(value, index_error)
		if type(value) ~= "string" then
			error("argument isn't string", index_error or 2)
		end
	end,

	is_function = function(value, index_error)
		if type(value) ~= "function" then
			error("argument isn't function", index_error or 2)
		end
	end,

	is_userdata = function(value, index_error)
		if type(value) ~= "userdata" then
			error("argument isn't userdata", index_error or 2)
		end
	end,

	is_thread = function(value, index_error)
		if type(value) ~= "thread" then
			error("argument isn't thread", index_error or 2)
		end
	end,

	is_table = function(value, index_error)
		if type(value) ~= "table" then
			error("argument isn't table", index_error or 2)
		end
	end,
}
