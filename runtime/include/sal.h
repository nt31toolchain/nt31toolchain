#ifndef NT31_SAL_H
#define NT31_SAL_H
/* Source annotations of later SDK versions (SAL 1 and SAL 2). They have no
   effect here. */
#define _In_
#define _In_opt_
#define _In_z_
#define _In_opt_z_
#define _In_count_(size)
#define _In_opt_count_(size)
#define _In_bytecount_(size)
#define _In_opt_bytecount_(size)
#define _In_reads_(size)
#define _In_reads_opt_(size)
#define _In_reads_z_(size)
#define _In_reads_bytes_(size)
#define _In_reads_bytes_opt_(size)
#define _In_reads_or_z_(size)
#define _In_range_(low, high)
#define _Out_
#define _Out_opt_
#define _Out_z_
#define _Out_cap_(size)
#define _Out_opt_cap_(size)
#define _Out_bytecap_(size)
#define _Out_z_cap_(size)
#define _Out_z_bytecap_(size)
#define _Out_writes_(size)
#define _Out_writes_opt_(size)
#define _Out_writes_z_(size)
#define _Out_writes_bytes_(size)
#define _Out_writes_bytes_opt_(size)
#define _Out_writes_to_(size, count)
#define _Out_writes_bytes_to_(size, count)
#define _Out_range_(low, high)
#define _Inout_
#define _Inout_opt_
#define _Inout_z_
#define _Inout_cap_(size)
#define _Inout_z_cap_(size)
#define _Inout_bytecap_(size)
#define _Inout_updates_(size)
#define _Inout_updates_opt_(size)
#define _Inout_updates_z_(size)
#define _Inout_updates_bytes_(size)
#define _Outptr_
#define _Outptr_opt_
#define _Outptr_result_maybenull_
#define _Outptr_result_buffer_(size)
#define _Outptr_result_bytebuffer_(size)
#define _COM_Outptr_
#define _COM_Outptr_opt_
#define _Deref_out_
#define _Deref_out_opt_
#define _Deref_out_range_(low, high)
#define _Ret_
#define _Ret_maybenull_
#define _Ret_notnull_
#define _Ret_z_
#define _Ret_writes_(size)
#define _Ret_writes_bytes_(size)
#define _Result_nullonfailure_
#define _Success_(expression)
#define _Check_return_
#define _Must_inspect_result_
#define _Use_decl_annotations_
#define _Null_terminated_
#define _NullNull_terminated_
#define _Printf_format_string_
#define _Scanf_format_string_
#define _Scanf_format_string_impl_
#define _Scanf_s_format_string_
#define _Format_string_impl_(kind, where)
#define _Pre_
#define _Post_
#define _Pre_z_
#define _Pre_notnull_
#define _Pre_maybenull_
#define _Post_z_
#define _Post_invalid_
#define _Post_ptr_invalid_
#define _Post_satisfies_(expression)
#define _Pre_satisfies_(expression)
#define _When_(expression, annotation)
#define _At_(target, annotation)
#define _Field_size_(size)
#define _Field_size_opt_(size)
#define _Field_size_bytes_(size)
#define _Field_size_part_(size, count)
#define _Field_z_
#define _Field_range_(low, high)
#define _Struct_size_bytes_(size)
#define _Analysis_assume_(expression)
#define _Analysis_noreturn_
#define _Notnull_
#define _Maybenull_
#define _Frees_ptr_
#define _Frees_ptr_opt_
#define _Reserved_
#define _Acquires_lock_(lock)
#define _Releases_lock_(lock)
#define _Requires_lock_held_(lock)
#define _Guarded_by_(lock)
#define _Interlocked_operand_
#define _In_reads_to_ptr_(pointer)
#define _Out_writes_to_ptr_(pointer)
#define _Out_writes_bytes_all_(size)
#define _Out_writes_all_(size)
#define _Always_(annotation)
#define _Return_type_success_(expression)
#define _Translates_Win32_to_HRESULT_(error)
#endif
