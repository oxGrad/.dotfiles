local claude_account = "personal" -- ponytail: module-level toggle, add a picker if a 3rd account shows up
local claude_in_buffer = false -- <leader>at: Claude fills the main window like a file, instead of the side split

-- Back to the file Claude covered in this window, or an empty buffer.
local function show_previous(win)
  vim.api.nvim_win_call(win, function()
    vim.cmd(vim.fn.buflisted(vim.fn.bufnr("#")) == 1 and "buffer #" or "enew")
  end)
end

-- The window a file would open in: the current one when it holds a file, else the widest (not the explorer).
local function main_win(buf)
  if vim.bo.buftype == "" then
    return vim.api.nvim_get_current_win()
  end
  local best
  for _, w in ipairs(vim.api.nvim_tabpage_list_wins(0)) do
    if
      vim.api.nvim_win_get_config(w).relative == ""
      and vim.api.nvim_win_get_buf(w) ~= buf
      and (not best or vim.api.nvim_win_get_width(w) > vim.api.nvim_win_get_width(best))
    then
      best = w
    end
  end
  return best
end

-- Shows the running Claude in the current layout. Its buffer outlives the split window, so the session carries over.
local function place_claude(buf)
  vim.bo[buf].buflisted = claude_in_buffer -- listed = a bufferline tab like any file
  if not claude_in_buffer then
    for _, w in ipairs(vim.fn.win_findbuf(buf)) do
      if not vim.w[w].snacks_win then
        show_previous(w)
      end
    end
    return require("claudecode.terminal").open()
  end
  local win = main_win(buf)
  if not win then
    return -- Claude is the only window, so it already fills the screen
  end
  for _, w in ipairs(vim.fn.win_findbuf(buf)) do
    pcall(vim.api.nvim_win_close, w, false) -- the side split
  end
  vim.api.nvim_set_current_win(win)
  vim.api.nvim_win_set_buf(win, buf) -- Snacks' BufEnter puts it in insert mode
  vim.wo[win][0].number, vim.wo[win][0].relativenumber = false, false
end

local function toggle_claude(account, env)
  return function()
    local term = require("claudecode.terminal")
    if claude_account ~= account then
      term.close()
      term.setup(nil, nil, env)
      claude_account = account
    end
    if not claude_in_buffer then
      return term.simple_toggle({})
    end
    local buf = term.get_active_terminal_bufnr()
    if buf and vim.api.nvim_get_current_buf() == buf then
      return show_previous(0)
    end
    if not buf then
      term.open() -- starts in the split, then moves over
      buf = term.get_active_terminal_bufnr()
    end
    if buf then
      place_claude(buf)
    end
  end
end

local function toggle_layout()
  claude_in_buffer = not claude_in_buffer
  local buf = require("claudecode.terminal").get_active_terminal_bufnr()
  if buf then
    place_claude(buf)
  end
  vim.notify("Claude opens in " .. (claude_in_buffer and "the main window" or "the side split"))
end

return {
  "coder/claudecode.nvim",
  dependencies = { "folke/snacks.nvim" },
  config = true,
  keys = {
    { "<leader>a", nil, desc = "AI/Claude Code" },
    { "<leader>ac", toggle_claude("personal", {}), desc = "Toggle Claude" },
    {
      "<leader>aw",
      toggle_claude("work", { CLAUDE_CONFIG_DIR = vim.fn.expand("~/.claude-work") }),
      desc = "Toggle Claude (work)",
    },
    { "<leader>at", toggle_layout, desc = "Toggle Claude split/main window" },
    { "<leader>af", "<cmd>ClaudeCodeFocus<cr>", desc = "Focus Claude" },
    { "<leader>ar", "<cmd>ClaudeCode --resume<cr>", desc = "Resume Claude" },
    { "<leader>aC", "<cmd>ClaudeCode --continue<cr>", desc = "Continue Claude" },
    { "<leader>am", "<cmd>ClaudeCodeSelectModel<cr>", desc = "Select Claude model" },
    { "<leader>ab", "<cmd>ClaudeCodeAdd %<cr>", desc = "Add current buffer" },
    { "<leader>as", "<cmd>ClaudeCodeSend<cr>", mode = "v", desc = "Send to Claude" },
    {
      "<leader>as",
      "<cmd>ClaudeCodeTreeAdd<cr>",
      desc = "Add file",
      ft = { "NvimTree", "neo-tree", "oil", "minifiles", "netrw" },
    },
    -- Diff management
    { "<leader>aa", "<cmd>ClaudeCodeDiffAccept<cr>", desc = "Accept diff" },
    { "<leader>ad", "<cmd>ClaudeCodeDiffDeny<cr>", desc = "Deny diff" },
  },
}
