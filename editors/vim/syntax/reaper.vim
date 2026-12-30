if exists("b:current_syntax")
  finish
endif

syn case match
syn match reaperComment "#.*$"
syn region reaperString start=+"+ skip=+\\[nrt"\\]+ end=+"+ contains=reaperEscape,reaperInvalidEscape
syn match reaperEscape "\\[nrt"\\]" contained
syn match reaperInvalidEscape "\\." contained
syn match reaperNumber "\<\d\+\(\.\d\+\)\?\>"
syn keyword reaperConstant true false nothing истина ложь ничего
syn keyword reaperDeclaration make vary change craft reg scenario пусть переменная изменить функция
syn keyword reaperControl yield emit when otherwise each in loop while continue and or not вернуть вывести если иначе для в цикл пока и или не
syn keyword reaperImport import export as импорт экспорт как
syn keyword reaperReserved module pub fn struct enum trait impl type const let mut return if else match region raw arena signal async await test comptime requires ensures unsafe extern drop where for break continue defer попытка обработать наконец бросить
syn keyword reaperType i8 i16 i32 i64 u8 u16 u32 u64 f32 f64 bool string unit option result Int Float Number Text Bool Unit Result Option List Map isize usize
syn match reaperConstant "\<[A-Z][A-Z0-9_]*\>"
syn match reaperCustomType "\<[A-Z][a-z][A-Za-z0-9_]*\>"
syn match reaperParameter "\<[[:alpha:]_][[:alnum:]_]*\ze\s*:"
syn keyword reaperBuiltin absolute_path accumulate aggregate amplify analysis_empty angle_between app_run ask assert calculate capsule_checkpoint capsule_list capsule_load capsule_restore capsule_save capsule_verify cartesianize chebyshev_distance chunk combine combine_variances compound compute concat consent_check consent_revoke contains convolve cosine_similarity couple cross_multiply de_gua_area distribute divmod_euclidean embedded_build_plan embedded_inspect embedded_profile embedded_targets embedded_toolchain ends_with err euclidean_distance euclidean_divmod expand exponentiate extend factorize ffi_bind ffi_close ffi_open file_close file_open file_read file_write filter first flatten fold fuse get has_key heap_collect heap_stats hyperbolic_hypotenuse impact_catalog impact_profile impact_rank impact_search is_divisible is_finite is_orthogonal iterate join keep kind law_of_cosines len lower manhattan_distance map map_alter map_err map_new map_ok map_values max_or maza_detach maza_links maza_refresh maza_status neko metric_dot minkowski_interval multiply none normalize_vector number octa8_assert_kind octa8_digest octa8_kind octa8_map octa8_pack octa8_unpack octa8_validate ok oplage_compare oplage_gpu_load oplage_gpu_normalize oplage_metrics option_is_none option_is_some option_or option_value pair parse_rfc3339 parseval_energy partition path_exists path_is_dir path_is_file path_join path_name path_stem path_suffix product proportional_split push pytyliki_analyze_file pytyliki_benchmark pytyliki_cpu_profile pytyliki_distance pytyliki_dot pytyliki_embedded_budget pytyliki_embedded_inspect pytyliki_embedded_profiles pytyliki_embedded_targets pytyliki_norm pytyliki_open pytyliki_orthogonal pytyliki_plugin_catalog pytyliki_plugin_info pytyliki_write_json quadratic_form quotient range read_json reciprocal_altitude reduce region_begin region_end remainder replace research_kernel_catalog research_kernel_plan resource_stats rest result_error result_is_err result_is_ok result_value reverse say scale_values size some sort_by sorted spherical_hypotenuse split split_limit squared_euclidean_distance starts_with stream sum take text to_float to_int to_str token_catalog token_info token_is_reserved trim try_float try_int try_rfc3339 unique unit_circle_residual upper vector_centroid vector_norm vector_normalize vector_projection ventusample_compare ventusample_metrics with_file write_json zip3_ok zip_ok
syn match reaperPunctuation ":"
syn match reaperOperator "::\|:=\|==\|!=\|<=\|>=\|//\|\*\*\|++\|\.\.\|->\|[+*/%<>=!-]"
syn match reaperFunction "\k\+\ze\s*("
syn match reaperProperty "\.\zs\k\+"

hi def link reaperComment Comment
hi def link reaperString String
hi def link reaperEscape SpecialChar
hi def link reaperInvalidEscape Error
hi def link reaperNumber Number
hi def link reaperConstant Constant
hi def link reaperDeclaration Statement
hi def link reaperControl Conditional
hi def link reaperImport Include
hi def link reaperReserved Special
hi def link reaperType Type
hi def link reaperCustomType Type
hi def link reaperParameter Identifier
hi def link reaperBuiltin Function
hi def link reaperOperator Operator
hi def link reaperFunction Function
hi def link reaperProperty Identifier
hi def link reaperPunctuation Punctuation

let b:current_syntax = "reaper"
