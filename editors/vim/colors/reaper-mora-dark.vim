" MORA Dark semantic palette for Vim and Neovim.
set background=dark
if exists('g:syntax_on')
  syntax reset
endif
let g:colors_name = 'reaper-mora-dark'
if has('termguicolors')
  set termguicolors
endif
hi Normal guifg=#F2F2F2 guibg=#101010 ctermfg=255 ctermbg=233
hi Comment guifg=#A4ADB5 gui=italic ctermfg=248 cterm=italic
hi Keyword guifg=#79B8FF gui=bold ctermfg=111 cterm=bold
hi Statement guifg=#79B8FF gui=bold ctermfg=111 cterm=bold
hi Conditional guifg=#FF8A80 gui=bold ctermfg=210 cterm=bold
hi Include guifg=#E8C477 ctermfg=222
hi Special guifg=#B88B78 gui=italic ctermfg=138 cterm=italic
hi String guifg=#A9C981 ctermfg=150
hi Number guifg=#F4BD73 ctermfg=222
hi Constant guifg=#84DCC6 gui=bold ctermfg=122 cterm=bold
hi Function guifg=#E6AE78 ctermfg=216
hi Type guifg=#8ED7E8 ctermfg=116
hi Operator guifg=#E18A9A ctermfg=211
hi SpecialChar guifg=#D9A5ED gui=bold ctermfg=183 cterm=bold
hi Error guifg=#FF7777 gui=underline ctermfg=203 cterm=underline
hi CursorLine guibg=#1A1A1A ctermbg=234
hi LineNr guifg=#777777 ctermfg=243
hi CursorLineNr guifg=#FFD700 gui=bold ctermfg=220 cterm=bold
hi Visual guibg=#3B3000 ctermbg=94
hi Search guifg=#101010 guibg=#FFD700 ctermfg=233 ctermbg=220
