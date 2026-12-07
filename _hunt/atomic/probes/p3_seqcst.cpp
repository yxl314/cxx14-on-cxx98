// p3_seqcst.cpp —— seq_cst 可观察性 litmus 探针（C++98 + pthread barrier）
//
// 三个标准反例（SC 语义下都不允许出现）：
//   1) 消息传递（MP）：data 先写、flag 后写；读者见 flag 必须见 data。
//   2) 存储缓冲（SB / Dekker）：x=1; r1=y 与 y=1; r2=x，不允许 (r1==0 && r2==0)。
//   3) IRIW：两个写者各写 x/y，两个读者以相反顺序读，不允许
//      (r1==1 && r2==0 && r3==1 && r4==0)。
// 每轮用 pthread_barrier 精确对齐；任何一次出现即记录（SC 违反）。
// 三种后端都跑；-O3 与 TSan 下各跑一遍。
#include <cxx14/atomic/atomic.hpp>
#include <pthread.h>
#include <cstdio>
#include <cstdlib>

typedef cxx14::atomic<int> AInt;
static long g_rounds = 200000;
static int g_violations = 0;

// ---------------- 1) 消息传递 ----------------
static AInt mp_flag(0);
static int mp_data = 0;
static pthread_barrier_t mp_bar;
static int mp_bad = 0;

static void *mp_writer(void *arg)
{
	(void)arg;
	for (long i = 0; i < g_rounds; ++i)
	{
		pthread_barrier_wait(&mp_bar); // 读者已重置
		mp_data = 42;
		mp_flag.store(1);
		pthread_barrier_wait(&mp_bar); // 读者已读
	}
	return 0;
}
static void *mp_reader(void *arg)
{
	(void)arg;
	for (long i = 0; i < g_rounds; ++i)
	{
		mp_flag.store(0);
		mp_data = -1;
		pthread_barrier_wait(&mp_bar);
		while (mp_flag.load() != 1)
		{
		}
		if (mp_data != 42)
			++mp_bad;
		pthread_barrier_wait(&mp_bar);
	}
	return 0;
}

// ---------------- 2) 存储缓冲（Dekker） ----------------
static AInt sb_x(0), sb_y(0);
static pthread_barrier_t sb_bar;
static int sb_bad = 0;
static int sb_r1 = -1, sb_r2 = -1;

static void *sb_t1(void *arg)
{
	(void)arg;
	for (long i = 0; i < g_rounds; ++i)
	{
		pthread_barrier_wait(&sb_bar); // main 已重置
		sb_x.store(1);
		sb_r1 = sb_y.load();
		pthread_barrier_wait(&sb_bar); // 两侧都完成
	}
	return 0;
}
static void *sb_t2(void *arg)
{
	(void)arg;
	for (long i = 0; i < g_rounds; ++i)
	{
		pthread_barrier_wait(&sb_bar);
		sb_y.store(1);
		sb_r2 = sb_x.load();
		pthread_barrier_wait(&sb_bar);
	}
	return 0;
}

// ---------------- 3) IRIW ----------------
static AInt ir_x(0), ir_y(0);
static pthread_barrier_t ir_bar;
static int ir_bad = 0;
static int ir_r1 = -1, ir_r2 = -1, ir_r3 = -1, ir_r4 = -1;

static void *ir_w1(void *arg)
{
	(void)arg;
	for (long i = 0; i < g_rounds; ++i)
	{
		pthread_barrier_wait(&ir_bar);
		ir_x.store(1);
		pthread_barrier_wait(&ir_bar);
	}
	return 0;
}
static void *ir_w2(void *arg)
{
	(void)arg;
	for (long i = 0; i < g_rounds; ++i)
	{
		pthread_barrier_wait(&ir_bar);
		ir_y.store(1);
		pthread_barrier_wait(&ir_bar);
	}
	return 0;
}
static void *ir_rd1(void *arg)
{
	(void)arg;
	for (long i = 0; i < g_rounds; ++i)
	{
		pthread_barrier_wait(&ir_bar);
		ir_r1 = ir_x.load();
		ir_r2 = ir_y.load();
		pthread_barrier_wait(&ir_bar);
	}
	return 0;
}
static void *ir_rd2(void *arg)
{
	(void)arg;
	for (long i = 0; i < g_rounds; ++i)
	{
		pthread_barrier_wait(&ir_bar);
		ir_r3 = ir_y.load();
		ir_r4 = ir_x.load();
		pthread_barrier_wait(&ir_bar);
	}
	return 0;
}

int main(int argc, char **argv)
{
	g_rounds = (argc > 1) ? atol(argv[1]) : 200000;
	std::printf("== p3_seqcst: rounds=%ld backend=%d ==\n", g_rounds,
	            (int)CXX14_ATOMIC_BACKEND);

	// 1) MP
	{
		pthread_barrier_init(&mp_bar, 0, 2);
		pthread_t w, r;
		pthread_create(&w, 0, mp_writer, 0);
		pthread_create(&r, 0, mp_reader, 0);
		pthread_join(w, 0);
		pthread_join(r, 0);
		pthread_barrier_destroy(&mp_bar);
		std::printf("MP violations=%d\n", mp_bad);
		g_violations += mp_bad;
	}
	// 2) SB
	{
		pthread_barrier_init(&sb_bar, 0, 3);
		pthread_t t1, t2;
		pthread_create(&t1, 0, sb_t1, 0);
		pthread_create(&t2, 0, sb_t2, 0);
		for (long i = 0; i < g_rounds; ++i)
		{
			sb_x.store(0);
			sb_y.store(0);
			sb_r1 = sb_r2 = -1;
			pthread_barrier_wait(&sb_bar); // 开始
			pthread_barrier_wait(&sb_bar); // 完成
			if (sb_r1 == 0 && sb_r2 == 0)
				++sb_bad;
		}
		pthread_join(t1, 0);
		pthread_join(t2, 0);
		pthread_barrier_destroy(&sb_bar);
		std::printf("SB violations=%d\n", sb_bad);
		g_violations += sb_bad;
	}
	// 3) IRIW
	{
		pthread_barrier_init(&ir_bar, 0, 5);
		pthread_t w1, w2, r1, r2;
		pthread_create(&w1, 0, ir_w1, 0);
		pthread_create(&w2, 0, ir_w2, 0);
		pthread_create(&r1, 0, ir_rd1, 0);
		pthread_create(&r2, 0, ir_rd2, 0);
		for (long i = 0; i < g_rounds; ++i)
		{
			ir_x.store(0);
			ir_y.store(0);
			ir_r1 = ir_r2 = ir_r3 = ir_r4 = -1;
			pthread_barrier_wait(&ir_bar);
			pthread_barrier_wait(&ir_bar);
			if (ir_r1 == 1 && ir_r2 == 0 && ir_r3 == 1 && ir_r4 == 0)
				++ir_bad;
		}
		pthread_join(w1, 0);
		pthread_join(w2, 0);
		pthread_join(r1, 0);
		pthread_join(r2, 0);
		pthread_barrier_destroy(&ir_bar);
		std::printf("IRIW violations=%d\n", ir_bad);
		g_violations += ir_bad;
	}
	std::printf("== p3_seqcst: total violations=%d ==\n", g_violations);
	return g_violations == 0 ? 0 : 1;
}
