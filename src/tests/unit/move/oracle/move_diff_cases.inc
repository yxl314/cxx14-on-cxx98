/* move 双标准差分用例表（C++98 可编译语法；ALG = cxx14 或 std）。 */

#define MV_DIFF_LIST(X) \
	X(trivial_int_value, 1) \
	X(trivial_enum_value, 1) \
	X(trivial_pointer_copy, 1) \
	X(trivial_member_pointer, 1) \
	X(class_move_source_state, 1) \
	X(class_move_copy_count, 1) \
	X(class_copy_fallback_move_if_noexcept, 1) \
	X(class_tag_move_if_noexcept_count, 1) \
	X(swap_class_values, 1) \
	X(swap_class_op_count, 1) \
	X(swap_copyonly_op_count, 1) \
	X(swap_union_values, 1) \
	X(swap_scalar_array, 1) \
	X(exchange_int_values, 1) \
	X(exchange_class_values, 1) \
	X(exchange_self_values, 1) \
	X(exchange_moveonly_values, 1) \
	X(move_array_noop, 1)

static long mv_case_trivial_int_value(long *aux)
{
	(void)aux;
	int a = 7;
	int b = ALG::move(a);
	return (long)b * 10 + a;
}

static long mv_case_trivial_enum_value(long *aux)
{
	(void)aux;
	MV_Enum e = mv_enum_b;
	MV_Enum f = ALG::move(e);
	return (long)e * 10 + (long)f;
}

static long mv_case_trivial_pointer_copy(long *aux)
{
	(void)aux;
	int buf[2] = {1, 2};
	int *p = buf;
	int *q = ALG::move(p);
	return (p == q && q == buf) ? 1 : 0;
}

static long mv_case_trivial_member_pointer(long *aux)
{
	(void)aux;
	MV_TagType obj(5);
	int MV_TagType::*mp = &MV_TagType::v;
	int MV_TagType::*mq = ALG::move(mp);
	return (long)(obj.*mq);
}

static long mv_case_class_move_source_state(long *aux)
{
	(void)aux;
	MV_TagType a(5);
	MV_TagType b(ALG::move(a));
	return (long)b.v * 10 + (a.v < 0 ? 1 : 0);
}

static long mv_case_class_move_copy_count(long *aux)
{
	(void)aux;
	mv_reset_counts();
	MV_TagType a(6);
	MV_TagType b(ALG::move(a));
	return (long)mv_copy_count();
}

static long mv_case_class_copy_fallback_move_if_noexcept(long *aux)
{
	(void)aux;
	mv_reset_counts();
	MV_CopyType a(3);
	MV_CopyType b(ALG::move_if_noexcept(a));
	return (long)b.v * 10 + mv_copy_count();
}

static long mv_case_class_tag_move_if_noexcept_count(long *aux)
{
	(void)aux;
	mv_reset_counts();
	MV_TagType a(4);
	MV_TagType b(ALG::move_if_noexcept(a));
	return (long)b.v * 10 + mv_move_count();
}

static long mv_case_swap_class_values(long *aux)
{
	(void)aux;
	MV_TagType a(1);
	MV_TagType b(2);
	ALG::swap(a, b);
	return (long)a.v * 10 + b.v;
}

static long mv_case_swap_class_op_count(long *aux)
{
	(void)aux;
	MV_TagType a(1);
	MV_TagType b(2);
	mv_reset_counts();
	ALG::swap(a, b);
	return (long)mv_move_count() * 10 + mv_copy_count();
}

static long mv_case_swap_copyonly_op_count(long *aux)
{
	(void)aux;
	MV_CopyType a(1);
	MV_CopyType b(2);
	mv_reset_counts();
	ALG::swap(a, b);
	return (long)mv_copy_count() * 10 + a.v + b.v;
}

static long mv_case_swap_union_values(long *aux)
{
	(void)aux;
	MV_Union a;
	MV_Union b;
	a.i = 1;
	b.i = 2;
	ALG::swap(a, b);
	return (long)a.i * 10 + b.i;
}

static long mv_case_swap_scalar_array(long *aux)
{
	(void)aux;
	int a[3] = {1, 2, 3};
	int b[3] = {4, 5, 6};
	ALG::swap(a, b);
	return (long)a[0] * 100 + a[2] * 10 + b[0];
}

static long mv_case_exchange_int_values(long *aux)
{
	(void)aux;
	int x = 1;
	int old = ALG::exchange(x, 2);
	return (long)old * 10 + x;
}

static long mv_case_exchange_class_values(long *aux)
{
	(void)aux;
	MV_CopyType a(3);
	MV_CopyType old = ALG::exchange(a, MV_CopyType(4));
	return (long)old.v * 10 + a.v;
}

static long mv_case_exchange_self_values(long *aux)
{
	(void)aux;
	MV_CopyType a(5);
	MV_CopyType old = ALG::exchange(a, a);
	return (long)old.v * 100 + a.v;
}

static long mv_case_exchange_moveonly_values(long *aux)
{
	(void)aux;
	MV_MoveOnly a(3);
#if __cplusplus >= 201103L
	MV_MoveOnly old = ALG::exchange(a, MV_MoveOnly(4));
	return (long)old.v * 10 + a.v;
#else
	MV_MoveOnly src(4);
	cxx14::rvalue<MV_MoveOnly> old = ALG::exchange(a, cxx14::move(src));
	return (long)old.get().v * 10 + a.v;
#endif
}

static long mv_case_move_array_noop(long *aux)
{
	(void)aux;
	int a[3] = {1, 2, 3};
	/* std::move(数组) 返回 int(&&)[3]、cxx14 返回 int(&)[3]（类型不同是 B 边界），
	   但“对数组 move 是 no-op、元素仍可写穿透”的可观察语义一致。 */
#if __cplusplus >= 201103L
	int(&&r)[3] = ALG::move(a);
#else
	int(&r)[3] = ALG::move(a);
#endif
	r[0] = 9;
	return (long)a[0];
}

