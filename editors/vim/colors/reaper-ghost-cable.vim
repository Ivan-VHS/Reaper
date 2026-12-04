" Reaper — Ghost & Cable palette for Vim and Neovim.
set background=dark
if exists('g:syntax_on')
  syntax reset
endif
let g:colors_name = 'reaper-ghost-cable'
if has('termguicolors')
  set termguicolors
endif

hi Normal guifg=#D5DCE2 guibg=#0B1015 ctermfg=253 ctermbg=233
hi Comment guifg=#71818F gui=italic ctermfg=102 cterm=italic
hi Keyword guifg=#57B9FF gui=bold ctermfg=117 cterm=bold
hi Special guifg=#C47B55 gui=italic ctermfg=173 cterm=italic
hi String guifg=#92A76C ctermfg=107
hi Number guifg=#E2AE5C ctermfg=221
hi Constant guifg=#83C8D7 gui=bold ctermfg=116 cterm=bold
hi Function guifg=#E4A56D ctermfg=215
hi Type guifg=#91B8C9 ctermfg=152
hi Operator guifg=#C96D64 ctermfg=167
hi SpecialChar guifg=#D0A8E4 gui=bold ctermfg=183 cterm=bold
hi Error guifg=#FF8C80 gui=underline ctermfg=203 cterm=underline
hi CursorLine guibg=#111A22 ctermbg=235
hi LineNr guifg=#667581 ctermfg=241
hi CursorLineNr guifg=#8DD5FF gui=bold ctermfg=159 cterm=bold
hi Visual guibg=#24394C ctermbg=239
hi Search guifg=#0B1015 guibg=#E2AE5C ctermfg=233 ctermbg=221
