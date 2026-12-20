/* ysgthreadcompat.h - std::thread, std::mutex, std::lock_guard, std::unique_lock,
   std::condition_variable and std::this_thread on POSIX threads.

   For libstdc++ built without thread support (_GLIBCXX_HAS_GTHREADS not defined),
   such as gcc 4.6.1 on HP-UX 11.11. There <thread>, <mutex> and
   <condition_variable> declare nothing, so these classes are put into std.
   Elsewhere this file does nothing.

   The build force-includes it in every C++ file (g++ -include).
   Define YSGTHR_TEST to get the classes in namespace ysgthr only (for tests on
   systems that have the real ones).
*/
#ifndef YSGTHREADCOMPAT_H_IS_INCLUDED
#define YSGTHREADCOMPAT_H_IS_INCLUDED

#ifdef __cplusplus

#include <cstddef>  /* bits/c++config.h: _GLIBCXX_HAS_GTHREADS */

#if !defined(_GLIBCXX_HAS_GTHREADS) || defined(YSGTHR_TEST)

#include <pthread.h>
#include <sched.h>
#include <time.h>
#include <errno.h>
#include <unistd.h>
#include <exception>
#include <functional>
#include <memory>
#include <utility>
#include <type_traits>
#include <chrono>

namespace ysgthr
{

class mutex
{
private:
	pthread_mutex_t m;
	mutex(const mutex &);
	mutex &operator=(const mutex &);
public:
	typedef pthread_mutex_t *native_handle_type;
	mutex() { pthread_mutex_init(&m,NULL); }
	~mutex() { pthread_mutex_destroy(&m); }
	void lock(void) { pthread_mutex_lock(&m); }
	bool try_lock(void) { return 0==pthread_mutex_trylock(&m); }
	void unlock(void) { pthread_mutex_unlock(&m); }
	native_handle_type native_handle(void) { return &m; }
};

struct defer_lock_t {};
struct try_to_lock_t {};
struct adopt_lock_t {};
static const defer_lock_t defer_lock=defer_lock_t();
static const try_to_lock_t try_to_lock=try_to_lock_t();
static const adopt_lock_t adopt_lock=adopt_lock_t();

template <class M>
class lock_guard
{
private:
	M &m;
	lock_guard(const lock_guard &);
	lock_guard &operator=(const lock_guard &);
public:
	typedef M mutex_type;
	explicit lock_guard(M &mm) : m(mm) { m.lock(); }
	lock_guard(M &mm,adopt_lock_t) : m(mm) {}
	~lock_guard() { m.unlock(); }
};

template <class M>
class unique_lock
{
private:
	M *m;
	bool owns;
	unique_lock(const unique_lock &);
	unique_lock &operator=(const unique_lock &);
public:
	typedef M mutex_type;
	unique_lock() : m(NULL),owns(false) {}
	explicit unique_lock(M &mm) : m(&mm),owns(false) { lock(); }
	unique_lock(M &mm,defer_lock_t) : m(&mm),owns(false) {}
	unique_lock(M &mm,try_to_lock_t) : m(&mm),owns(mm.try_lock()) {}
	unique_lock(M &mm,adopt_lock_t) : m(&mm),owns(true) {}
	unique_lock(unique_lock &&o) : m(o.m),owns(o.owns) { o.m=NULL; o.owns=false; }
	unique_lock &operator=(unique_lock &&o)
	{
		if(owns) { m->unlock(); }
		m=o.m; owns=o.owns;
		o.m=NULL; o.owns=false;
		return *this;
	}
	~unique_lock() { if(owns) { m->unlock(); } }
	void lock(void) { m->lock(); owns=true; }
	bool try_lock(void) { owns=m->try_lock(); return owns; }
	void unlock(void) { m->unlock(); owns=false; }
	bool owns_lock(void) const { return owns; }
	explicit operator bool() const { return owns; }
	M *mutex(void) const { return m; }
	M *release(void) { M *r=m; m=NULL; owns=false; return r; }
};

class condition_variable
{
private:
	pthread_cond_t c;
	condition_variable(const condition_variable &);
	condition_variable &operator=(const condition_variable &);
public:
	condition_variable() { pthread_cond_init(&c,NULL); }
	~condition_variable() { pthread_cond_destroy(&c); }
	void notify_one(void) { pthread_cond_signal(&c); }
	void notify_all(void) { pthread_cond_broadcast(&c); }
	void wait(unique_lock <mutex> &lock) { pthread_cond_wait(&c,lock.mutex()->native_handle()); }
	template <class Pred>
	void wait(unique_lock <mutex> &lock,Pred pred) { while(!pred()) { wait(lock); } }
};

class thread
{
private:
	struct RunnerBase
	{
		virtual ~RunnerBase() {}
		virtual void Run(void)=0;
	};
	template <class F>
	struct Runner : public RunnerBase
	{
		F f;
		template <class G> explicit Runner(G &&g) : f(std::forward <G>(g)) {}
		void Run(void) { f(); }
	};
	static void *Entry(void *p)
	{
		std::unique_ptr <RunnerBase> r(static_cast <RunnerBase *>(p));
		r->Run();
		return NULL;
	}

	pthread_t th;
	bool active;

	thread(const thread &);
	thread &operator=(const thread &);

	template <class G>
	void Start(G &&g)
	{
		RunnerBase *r=new Runner <typename std::decay <G>::type>(std::forward <G>(g));
		pthread_attr_t attr;
		pthread_attr_init(&attr);
		pthread_attr_setstacksize(&attr,4*1024*1024);  /* HP-UX default is 64KB */
		if(0!=pthread_create(&th,&attr,Entry,r))
		{
			pthread_attr_destroy(&attr);
			delete r;
			std::terminate();
		}
		pthread_attr_destroy(&attr);
		active=true;
	}

public:
	thread() : active(false) {}
	template <class F,class... Args,
	          class=typename std::enable_if <!std::is_same <typename std::decay <F>::type,thread>::value>::type>
	explicit thread(F &&f,Args&&... args) : active(false)
	{
		Start(std::bind(std::forward <F>(f),std::forward <Args>(args)...));
	}
	thread(thread &&o) : th(o.th),active(o.active) { o.active=false; }
	thread &operator=(thread &&o)
	{
		if(active) { std::terminate(); }
		th=o.th; active=o.active;
		o.active=false;
		return *this;
	}
	~thread() { if(active) { std::terminate(); } }

	bool joinable(void) const { return active; }
	void join(void) { if(active) { pthread_join(th,NULL); active=false; } }
	void detach(void) { if(active) { pthread_detach(th); active=false; } }
	void swap(thread &o) { std::swap(th,o.th); std::swap(active,o.active); }

	static unsigned int hardware_concurrency(void)
	{
#if defined(__hpux)
		int n=pthread_num_processors_np();
#elif defined(_SC_NPROCESSORS_ONLN)
		long n=sysconf(_SC_NPROCESSORS_ONLN);
#else
		long n=1;
#endif
		return (0<n ? (unsigned int)n : 1);
	}
};

namespace this_thread
{
	inline void yield(void) { sched_yield(); }
	template <class Rep,class Period>
	void sleep_for(const std::chrono::duration <Rep,Period> &d)
	{
		long long ns=std::chrono::duration_cast <std::chrono::nanoseconds>(d).count();
		if(ns<=0) { return; }
		struct timespec ts,rem;
		ts.tv_sec=(time_t)(ns/1000000000LL);
		ts.tv_nsec=(long)(ns%1000000000LL);
		while(0!=nanosleep(&ts,&rem) && EINTR==errno) { ts=rem; }
	}
}

}  /* namespace ysgthr */

#ifndef YSGTHR_TEST
namespace std
{
	using ysgthr::mutex;
	using ysgthr::defer_lock_t;
	using ysgthr::try_to_lock_t;
	using ysgthr::adopt_lock_t;
	using ysgthr::defer_lock;
	using ysgthr::try_to_lock;
	using ysgthr::adopt_lock;
	using ysgthr::lock_guard;
	using ysgthr::unique_lock;
	using ysgthr::condition_variable;
	using ysgthr::thread;
	namespace this_thread
	{
		using ysgthr::this_thread::yield;
		using ysgthr::this_thread::sleep_for;
	}
}
#endif

#endif  /* no gthreads */
#endif  /* __cplusplus */
#endif
