" Reaper — Ghost & Cable palette for Vim and Neovim.
set background=dark
if exists('g:syntax_on')
  syntax reset
endif
let g:colors_name = 'reaper-ghost-cable'
if has('termguicolors')
  set termguicolors
endif

hi Normal guifg=#E7EDF5 guibg=#080E14 ctermfg=255 ctermbg=232
hi Comment guifg=#A1ADB8 gui=italic ctermfg=109 cterm=italic
hi Keyword guifg=#C792EA gui=bold ctermfg=117 cterm=bold
hi Statement guifg=#C792EA gui=bold ctermfg=117 cterm=bold
hi Conditional guifg=#FF9E64 gui=bold ctermfg=203 cterm=bold
hi Include guifg=#B4A0F5 ctermfg=141
hi Special guifg=#B7A1C8 gui=italic ctermfg=183 cterm=italic
hi String guifg=#C3E88D ctermfg=192
hi Number guifg=#F78C6C ctermfg=209
hi Constant guifg=#FFCB6B gui=bold ctermfg=221 cterm=bold
hi Function guifg=#82AAFF ctermfg=111
hi Type guifg=#56D6C9 ctermfg=86
hi Operator guifg=#D6DEEB ctermfg=253
hi SpecialChar guifg=#D9A5ED gui=bold ctermfg=183 cterm=bold
hi Error guifg=#FF7777 gui=underline ctermfg=203 cterm=underline
hi CursorLine guibg=#101A23 ctermbg=234
hi LineNr guifg=#71808B ctermfg=243
hi CursorLineNr guifg=#A5D9F1 gui=bold ctermfg=159 cterm=bold
hi Visual guibg=#244B65 ctermbg=24
hi Search guifg=#080E14 guibg=#F78C6C ctermfg=232 ctermbg=222

hi Identifier guifg=#E7EDF5 ctermfg=255
hi PreProc guifg=#B4A0F5 ctermfg=141
hi Tag guifg=#A8C8B3 ctermfg=115

" Reaper Spectrum semantic-role overrides (dark palette).
hi reaperBuiltin guifg=#4FC1FF ctermfg=81
hi reaperParameter guifg=#E3CBA5 ctermfg=223
hi reaperProperty guifg=#A8C8B3 ctermfg=151
hi reaperCustomType guifg=#56D6C9 ctermfg=86
hi reaperConstant guifg=#FFCB6B gui=bold ctermfg=221 cterm=bold