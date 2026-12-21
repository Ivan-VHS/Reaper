" Reaper — Ghost & Cable palette for Vim and Neovim.
set background=dark
if exists('g:syntax_on')
  syntax reset
endif
let g:colors_name = 'reaper-ghost-cable'
if has('termguicolors')
  set termguicolors
endif

hi Normal guifg=#E1E8ED guibg=#080E14 ctermfg=255 ctermbg=232
hi Comment guifg=#91A0AA gui=italic ctermfg=109 cterm=italic
hi Keyword guifg=#73C2F0 gui=bold ctermfg=117 cterm=bold
hi Statement guifg=#73C2F0 gui=bold ctermfg=117 cterm=bold
hi Conditional guifg=#E17A70 gui=bold ctermfg=203 cterm=bold
hi Include guifg=#D5B477 ctermfg=179
hi Special guifg=#BD927E gui=italic ctermfg=138 cterm=italic
hi String guifg=#AFC58A ctermfg=150
hi Number guifg=#F0BD72 ctermfg=222
hi Constant guifg=#91D4C3 gui=bold ctermfg=115 cterm=bold
hi Function guifg=#E4B17B ctermfg=216
hi Type guifg=#9DD7E7 ctermfg=159
hi Operator guifg=#D98C8A ctermfg=174
hi SpecialChar guifg=#D7A6E4 gui=bold ctermfg=183 cterm=bold
hi Error guifg=#FF9C94 gui=underline ctermfg=203 cterm=underline
hi CursorLine guibg=#101A23 ctermbg=234
hi LineNr guifg=#71808B ctermfg=243
hi CursorLineNr guifg=#A5D9F1 gui=bold ctermfg=159 cterm=bold
hi Visual guibg=#244B65 ctermbg=24
hi Search guifg=#080E14 guibg=#F0BD72 ctermfg=232 ctermbg=222
