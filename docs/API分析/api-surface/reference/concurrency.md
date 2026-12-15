# reference 公开面：concurrency

> 自动生成，勿手工编辑；完整字段见同目录 CSV/JSONL。

| kind | qualname | signature | template/constraints | 多态 | include | source |
|---|---|---|---|---|---|---|
| class | std::condition_variable |  | template<typename _Predicate> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/condition_variable:65 |
| class | std::condition_variable_any |  | template<typename _Lock> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/condition_variable:187 |
| class | std::future |  |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:836 |
| class | std::future_error |  |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:95 |
| class | std::mutex |  |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:86 |
| class | std::promise |  |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1231 |
| class | std::recursive_mutex |  |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/mutex:91 |
| class | std::recursive_timed_mutex |  | template<class _Rep, class _Period> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/mutex:234 |
| class | std::shared_future |  |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:958 |
| class | std::shared_timed_mutex |  | template<typename _Rep, typename _Period> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/shared_mutex:361 |
| class | std::thread |  | template<class _CharT, class _Traits> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/thread:61 |
| class | std::thread::id |  | template<class _CharT, class _Traits> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/thread:76 |
| class | std::timed_mutex |  | template<class _Rep, class _Period> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/mutex:175 |
| class_partial_specialization | std::future |  | template<typename _Res> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:793 |
| class_partial_specialization | std::packaged_task |  | template<typename _Res, typename... _ArgTypes> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1474 |
| class_partial_specialization | std::promise |  | template<typename _Res> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1141 |
| class_partial_specialization | std::shared_future |  | template<typename _Res> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:919 |
| class_partial_specialization | std::uses_allocator |  | template<typename _Res, typename _Alloc> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1135 |
| class_partial_specialization | std::uses_allocator |  | template<typename _Res, typename _Alloc> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1582 |
| class_template | std::future |  | template<typename _Res> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:750 |
| class_template | std::lock_guard |  | template<typename _Mutex> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:156 |
| class_template | std::packaged_task |  | template<typename _Signature> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:121 |
| class_template | std::promise |  | template<typename _Res> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1030 |
| class_template | std::shared_future |  | template<typename _Res> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:880 |
| class_template | std::shared_lock |  | template<typename _Mutex> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/shared_mutex:543 |
| class_template | std::unique_lock |  | template<typename _Mutex> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:185 |
| constructor | std::adopt_lock_t::adopt_lock_t | adopt_lock_t() |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:139 |
| constructor | std::condition_variable::condition_variable | condition_variable() |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/condition_variable:79 |
| constructor | std::condition_variable::condition_variable | condition_variable(const condition_variable&) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/condition_variable:82 |
| constructor | std::condition_variable_any::condition_variable_any | condition_variable_any() |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/condition_variable:221 |
| constructor | std::condition_variable_any::condition_variable_any | condition_variable_any(const condition_variable_any&) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/condition_variable:224 |
| constructor | std::defer_lock_t::defer_lock_t | defer_lock_t() |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:132 |
| constructor | std::future::future | future() |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:851 |
| constructor | std::future::future | future(const future&) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:857 |
| constructor | std::future::future | future(future&& __uf) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:854 |
| constructor | std::future::future<_Res> | future() |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:765 |
| constructor | std::future::future<_Res> | future(const future&) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:771 |
| constructor | std::future::future<_Res> | future(future&& __uf) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:768 |
| constructor | std::future::future<type-parameter-0-0 &> | future() |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:808 |
| constructor | std::future::future<type-parameter-0-0 &> | future(const future&) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:814 |
| constructor | std::future::future<type-parameter-0-0 &> | future(future&& __uf) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:811 |
| constructor | std::future_error::future_error | future_error(error_code __ec) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:100 |
| constructor | std::lock_guard::lock_guard<_Mutex> | lock_guard(const lock_guard&) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:170 |
| constructor | std::lock_guard::lock_guard<_Mutex> | lock_guard(mutex_type& __m) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:161 |
| constructor | std::lock_guard::lock_guard<_Mutex> | lock_guard(mutex_type& __m, adopt_lock_t) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:164 |
| constructor | std::mutex::mutex | mutex() |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:94 |
| constructor | std::mutex::mutex | mutex(const mutex&) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:97 |
| constructor | std::once_flag::once_flag | once_flag() |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/mutex:567 |
| constructor | std::once_flag::once_flag | once_flag(const once_flag&) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/mutex:570 |
| constructor | std::packaged_task::packaged_task<type-parameter-0-0 (type-parameter-0-1...)> | packaged_task() |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1481 |
| constructor | std::packaged_task::packaged_task<type-parameter-0-0 (type-parameter-0-1...)> | packaged_task(const packaged_task&) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1514 |
| constructor | std::packaged_task::packaged_task<type-parameter-0-0 (type-parameter-0-1...)> | packaged_task(packaged_task&& __other) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1522 |
| constructor | std::promise::promise | promise() |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1243 |
| constructor | std::promise::promise | promise(const promise&) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1267 |
| constructor | std::promise::promise | promise(promise&& __rhs) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1248 |
| constructor | std::promise::promise<_Res> | promise() |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1042 |
| constructor | std::promise::promise<_Res> | promise(const promise&) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1064 |
| constructor | std::promise::promise<_Res> | promise(promise&& __rhs) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1047 |
| constructor | std::promise::promise<type-parameter-0-0 &> | promise() |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1153 |
| constructor | std::promise::promise<type-parameter-0-0 &> | promise(const promise&) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1175 |
| constructor | std::promise::promise<type-parameter-0-0 &> | promise(promise&& __rhs) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1158 |
| constructor | std::recursive_mutex::recursive_mutex | recursive_mutex() |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/mutex:96 |
| constructor | std::recursive_mutex::recursive_mutex | recursive_mutex(const recursive_mutex&) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/mutex:99 |
| constructor | std::recursive_timed_mutex::recursive_timed_mutex | recursive_timed_mutex() |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/mutex:241 |
| constructor | std::recursive_timed_mutex::recursive_timed_mutex | recursive_timed_mutex(const recursive_timed_mutex&) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/mutex:244 |
| constructor | std::shared_future::shared_future | shared_future() |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:963 |
| constructor | std::shared_future::shared_future | shared_future(const shared_future& __sf) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:966 |
| constructor | std::shared_future::shared_future | shared_future(future<void>&& __uf) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:969 |
| constructor | std::shared_future::shared_future | shared_future(shared_future&& __sf) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:974 |
| constructor | std::shared_future::shared_future<_Res> | shared_future() |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:885 |
| constructor | std::shared_future::shared_future<_Res> | shared_future(const shared_future& __sf) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:888 |
| constructor | std::shared_future::shared_future<_Res> | shared_future(future<_Res>&& __uf) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:891 |
| constructor | std::shared_future::shared_future<_Res> | shared_future(shared_future&& __sf) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:896 |
| constructor | std::shared_future::shared_future<type-parameter-0-0 &> | shared_future() |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:924 |
| constructor | std::shared_future::shared_future<type-parameter-0-0 &> | shared_future(const shared_future& __sf) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:927 |
| constructor | std::shared_future::shared_future<type-parameter-0-0 &> | shared_future(future<_Res&>&& __uf) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:930 |
| constructor | std::shared_future::shared_future<type-parameter-0-0 &> | shared_future(shared_future&& __sf) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:935 |
| constructor | std::shared_lock::shared_lock<_Mutex> | shared_lock() |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/shared_mutex:550 |
| constructor | std::shared_lock::shared_lock<_Mutex> | shared_lock(mutex_type& __m) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/shared_mutex:553 |
| constructor | std::shared_lock::shared_lock<_Mutex> | shared_lock(mutex_type& __m, adopt_lock_t) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/shared_mutex:562 |
| constructor | std::shared_lock::shared_lock<_Mutex> | shared_lock(mutex_type& __m, defer_lock_t) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/shared_mutex:556 |
| constructor | std::shared_lock::shared_lock<_Mutex> | shared_lock(mutex_type& __m, try_to_lock_t) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/shared_mutex:559 |
| constructor | std::shared_lock::shared_lock<_Mutex> | shared_lock(shared_lock const&) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/shared_mutex:581 |
| constructor | std::shared_lock::shared_lock<_Mutex> | shared_lock(shared_lock&& __sl) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/shared_mutex:584 |
| constructor | std::shared_timed_mutex::shared_timed_mutex | shared_timed_mutex() |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/shared_mutex:370 |
| constructor | std::shared_timed_mutex::shared_timed_mutex | shared_timed_mutex(const shared_timed_mutex&) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/shared_mutex:373 |
| constructor | std::thread::id::id | id() |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/thread:81 |
| constructor | std::thread::id::id | id(native_handle_type __id) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/thread:84 |
| constructor | std::thread::thread | thread() |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/thread:117 |
| constructor | std::thread::thread | thread(const thread&&) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/thread:122 |
| constructor | std::thread::thread | thread(const thread&) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/thread:121 |
| constructor | std::thread::thread | thread(thread&& __t) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/thread:124 |
| constructor | std::thread::thread | thread(thread&) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/thread:120 |
| constructor | std::timed_mutex::timed_mutex | timed_mutex() |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/mutex:181 |
| constructor | std::timed_mutex::timed_mutex | timed_mutex(const timed_mutex&) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/mutex:184 |
| constructor | std::try_to_lock_t::try_to_lock_t | try_to_lock_t() |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:135 |
| constructor | std::unique_lock::unique_lock<_Mutex> | unique_lock() |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:190 |
| constructor | std::unique_lock::unique_lock<_Mutex> | unique_lock(const unique_lock&) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:235 |
| constructor | std::unique_lock::unique_lock<_Mutex> | unique_lock(mutex_type& __m) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:194 |
| constructor | std::unique_lock::unique_lock<_Mutex> | unique_lock(mutex_type& __m, adopt_lock_t) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:209 |
| constructor | std::unique_lock::unique_lock<_Mutex> | unique_lock(mutex_type& __m, defer_lock_t) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:201 |
| constructor | std::unique_lock::unique_lock<_Mutex> | unique_lock(mutex_type& __m, try_to_lock_t) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:205 |
| constructor | std::unique_lock::unique_lock<_Mutex> | unique_lock(unique_lock&& __u) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:238 |
| conversion_function | std::shared_lock::operator bool | bool () const noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/shared_mutex:654 |
| conversion_function | std::unique_lock::operator bool | bool () const noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:348 |
| destructor | std::condition_variable::~condition_variable | ~condition_variable() |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/condition_variable:80 |
| destructor | std::condition_variable_any::~condition_variable_any | ~condition_variable_any() |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/condition_variable:222 |
| destructor | std::future_error::~future_error | ~future_error() |  | virtual | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:104 |
| destructor | std::lock_guard::~lock_guard<_Mutex> | ~lock_guard() |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:167 |
| destructor | std::mutex::~mutex | ~mutex() |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:95 |
| destructor | std::packaged_task::~packaged_task<type-parameter-0-0 (type-parameter-0-1...)> | ~packaged_task() |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1507 |
| destructor | std::promise::~promise | ~promise() |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1269 |
| destructor | std::promise::~promise<_Res> | ~promise() |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1066 |
| destructor | std::promise::~promise<type-parameter-0-0 &> | ~promise() |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1177 |
| destructor | std::recursive_mutex::~recursive_mutex | ~recursive_mutex() |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/mutex:97 |
| destructor | std::recursive_timed_mutex::~recursive_timed_mutex | ~recursive_timed_mutex() |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/mutex:242 |
| destructor | std::shared_lock::~shared_lock<_Mutex> | ~shared_lock() |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/shared_mutex:575 |
| destructor | std::shared_timed_mutex::~shared_timed_mutex | ~shared_timed_mutex() |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/shared_mutex:371 |
| destructor | std::thread::~thread | ~thread() |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/thread:143 |
| destructor | std::timed_mutex::~timed_mutex | ~timed_mutex() |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/mutex:182 |
| destructor | std::unique_lock::~unique_lock<_Mutex> | ~unique_lock() |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:229 |
| enum | std::cv_status |  |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/condition_variable:62 |
| enum | std::future_errc |  |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:65 |
| enum | std::future_status |  |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:164 |
| enum | std::launch |  |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:127 |
| enumerator | std::cv_status::no_timeout |  |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/condition_variable:62 |
| enumerator | std::cv_status::timeout |  |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/condition_variable:62 |
| enumerator | std::future_errc::broken_promise |  |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:70 |
| enumerator | std::future_errc::future_already_retrieved |  |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:67 |
| enumerator | std::future_errc::no_state |  |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:69 |
| enumerator | std::future_errc::promise_already_satisfied |  |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:68 |
| enumerator | std::future_status::deferred |  |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:168 |
| enumerator | std::future_status::ready |  |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:166 |
| enumerator | std::future_status::timeout |  |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:167 |
| enumerator | std::launch::async |  |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:129 |
| enumerator | std::launch::deferred |  |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:130 |
| function | std::future_category | const error_category &() noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:79 |
| function | std::make_error_code | error_code (future_errc) noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:83 |
| function | std::make_error_condition | error_condition (future_errc) noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:88 |
| function | std::notify_all_at_thread_exit | void (condition_variable &, unique_lock<mutex>) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/condition_variable:175 |
| function | std::operator!= | bool (thread::id, thread::id) noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/thread:235 |
| function | std::operator& | launch (launch, launch) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:133 |
| function | std::operator&= | launch &(launch &, launch) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:154 |
| function | std::operator< | bool (thread::id, thread::id) noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/thread:101 |
| function | std::operator<= | bool (thread::id, thread::id) noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/thread:239 |
| function | std::operator== | bool (thread::id, thread::id) noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/thread:91 |
| function | std::operator> | bool (thread::id, thread::id) noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/thread:243 |
| function | std::operator>= | bool (thread::id, thread::id) noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/thread:247 |
| function | std::operator^ | launch (launch, launch) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:145 |
| function | std::operator^= | launch &(launch &, launch) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:160 |
| function | std::operator\| | launch (launch, launch) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:139 |
| function | std::operator\|= | launch &(launch &, launch) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:157 |
| function | std::operator~ | launch (launch) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:151 |
| function | std::swap | void (thread &, thread &) noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/thread:231 |
| function | std::this_thread::get_id | thread::id () noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/thread:283 |
| function | std::this_thread::yield | void () noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/thread:298 |
| function_template | std::async | future<__async_result_of<_Fn, _Args...>> (_Fn &&, _Args &&...) | template<typename _Fn, typename... _Args> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:183 |
| function_template | std::async | future<__async_result_of<_Fn, _Args...>> (launch, _Fn &&, _Args &&...) | template<typename _Fn, typename... _Args> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:179 |
| function_template | std::async | future<__async_result_of<_Fn, _Args...>> (launch, _Fn &&, _Args &&...) | template<typename _Fn, typename... _Args> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:756 |
| function_template | std::call_once | void (once_flag &, _Callable &&, _Args &&...) | template<typename _Callable, typename... _Args> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/mutex:576 |
| function_template | std::condition_variable::wait | void (unique_lock<mutex> &, _Predicate) | template<typename _Predicate> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/condition_variable:96 |
| function_template | std::condition_variable::wait_for | bool (unique_lock<mutex> &, const chrono::duration<_Rep, _Period> &, _Predicate) | template<typename _Rep, typename _Period, typename _Predicate> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/condition_variable:142 |
| function_template | std::condition_variable::wait_for | cv_status (unique_lock<mutex> &, const chrono::duration<_Rep, _Period> &) | template<typename _Rep, typename _Period> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/condition_variable:136 |
| function_template | std::condition_variable::wait_until | bool (unique_lock<mutex> &, const chrono::time_point<_Clock, _Duration> &, _Predicate) | template<typename _Clock, typename _Duration, typename _Predicate> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/condition_variable:124 |
| function_template | std::condition_variable::wait_until | cv_status (unique_lock<mutex> &, const chrono::time_point<_Clock, _Duration> &) | template<typename _Clock, typename _Duration> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/condition_variable:110 |
| function_template | std::condition_variable::wait_until | cv_status (unique_lock<mutex> &, const chrono::time_point<__clock_t, _Duration> &) | template<typename _Duration> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/condition_variable:104 |
| function_template | std::condition_variable_any::wait | void (_Lock &) | template<typename _Lock> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/condition_variable:243 |
| function_template | std::condition_variable_any::wait | void (_Lock &, _Predicate) | template<typename _Lock, typename _Predicate> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/condition_variable:257 |
| function_template | std::condition_variable_any::wait_for | bool (_Lock &, const chrono::duration<_Rep, _Period> &, _Predicate) | template<typename _Lock, typename _Rep, typename _Period, typename _Predicate> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/condition_variable:298 |
| function_template | std::condition_variable_any::wait_for | cv_status (_Lock &, const chrono::duration<_Rep, _Period> &) | template<typename _Lock, typename _Rep, typename _Period> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/condition_variable:292 |
| function_template | std::condition_variable_any::wait_until | bool (_Lock &, const chrono::time_point<_Clock, _Duration> &, _Predicate) | template<typename _Lock, typename _Clock, typename _Duration, typename _Predicate> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/condition_variable:280 |
| function_template | std::condition_variable_any::wait_until | cv_status (_Lock &, const chrono::time_point<_Clock, _Duration> &) | template<typename _Lock, typename _Clock, typename _Duration> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/condition_variable:265 |
| function_template | std::lock | void (_L1 &, _L2 &, _L3 &...) | template<typename _L1, typename _L2, typename... _L3> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/mutex:540 |
| function_template | std::operator<< | basic_ostream<_CharT, _Traits> &(basic_ostream<_CharT, _Traits> &, thread::id) | template<class _CharT, class _Traits> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/thread:110 |
| function_template | std::packaged_task::packaged_task<type-parameter-0-0 (type-parameter-0-1...)> | void (_Fn &&) | template<typename _Fn, typename = typename __constrain_pkgdtask<packaged_task, _Fn>::__type> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1492 |
| function_template | std::packaged_task::packaged_task<type-parameter-0-0 (type-parameter-0-1...)> | void (allocator_arg_t, const _Alloc &, _Fn &&) | template<typename _Fn, typename _Alloc, typename = typename __constrain_pkgdtask<packaged_task, _Fn>::__type> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1502 |
| function_template | std::packaged_task::packaged_task<type-parameter-0-0 (type-parameter-0-1...)> | void (allocator_arg_t, const _Allocator &) noexcept | template<typename _Allocator> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1486 |
| function_template | std::packaged_task::packaged_task<type-parameter-0-0 (type-parameter-0-1...)> | void (allocator_arg_t, const _Allocator &, const packaged_task<type-parameter-0-0 (type-parameter-0-1...)> &) | template<typename _Allocator> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1518 |
| function_template | std::packaged_task::packaged_task<type-parameter-0-0 (type-parameter-0-1...)> | void (allocator_arg_t, const _Allocator &, packaged_task<type-parameter-0-0 (type-parameter-0-1...)> &&) noexcept | template<typename _Allocator> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1526 |
| function_template | std::promise::promise | void (allocator_arg_t, const _Allocator &) | template<typename _Allocator> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1254 |
| function_template | std::promise::promise | void (allocator_arg_t, const _Allocator &, promise<void> &&) | template<typename _Allocator> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1262 |
| function_template | std::promise::promise<_Res> | void (allocator_arg_t, const _Allocator &) | template<typename _Allocator> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1053 |
| function_template | std::promise::promise<_Res> | void (allocator_arg_t, const _Allocator &, promise<_Res> &&) | template<typename _Allocator> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1059 |
| function_template | std::promise::promise<type-parameter-0-0 &> | void (allocator_arg_t, const _Allocator &) | template<typename _Allocator> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1164 |
| function_template | std::promise::promise<type-parameter-0-0 &> | void (allocator_arg_t, const _Allocator &, promise<type-parameter-0-0 &> &&) | template<typename _Allocator> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1170 |
| function_template | std::recursive_timed_mutex::try_lock_for | bool (const chrono::duration<_Rep, _Period> &) | template<class _Rep, class _Period> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/mutex:266 |
| function_template | std::recursive_timed_mutex::try_lock_until | bool (const chrono::time_point<_Clock, _Duration> &) | template<class _Clock, class _Duration> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/mutex:271 |
| function_template | std::shared_lock::shared_lock<_Mutex> | void (mutex_type &, const chrono::duration<_Rep, _Period> &) | template<typename _Rep, typename _Period> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/shared_mutex:571 |
| function_template | std::shared_lock::shared_lock<_Mutex> | void (mutex_type &, const chrono::time_point<_Clock, _Duration> &) | template<typename _Clock, typename _Duration> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/shared_mutex:566 |
| function_template | std::shared_lock::try_lock_for | bool (const chrono::duration<_Rep, _Period> &) | template<typename _Rep, typename _Period> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/shared_mutex:611 |
| function_template | std::shared_lock::try_lock_until | bool (const chrono::time_point<_Clock, _Duration> &) | template<typename _Clock, typename _Duration> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/shared_mutex:619 |
| function_template | std::shared_timed_mutex::try_lock_for | bool (const chrono::duration<_Rep, _Period> &) | template<typename _Rep, typename _Period> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/shared_mutex:384 |
| function_template | std::shared_timed_mutex::try_lock_shared_for | bool (const chrono::duration<_Rep, _Period> &) | template<typename _Rep, typename _Period> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/shared_mutex:397 |
| function_template | std::shared_timed_mutex::try_lock_shared_until | bool (const chrono::time_point<_Clock, _Duration> &) | template<typename _Clock, typename _Duration> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/shared_mutex:483 |
| function_template | std::shared_timed_mutex::try_lock_shared_until | bool (const chrono::time_point<__clock_t, _Duration> &) | template<typename _Duration> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/shared_mutex:445 |
| function_template | std::shared_timed_mutex::try_lock_until | bool (const chrono::time_point<_Clock, _Duration> &) | template<typename _Clock, typename _Duration> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/shared_mutex:431 |
| function_template | std::shared_timed_mutex::try_lock_until | bool (const chrono::time_point<__clock_t, _Duration> &) | template<typename _Duration> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/shared_mutex:408 |
| function_template | std::swap | void (packaged_task<_Res (_ArgTypes...)> &, packaged_task<_Res (_ArgTypes...)> &) noexcept | template<typename _Res, typename... _ArgTypes> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1577 |
| function_template | std::swap | void (promise<_Res> &, promise<_Res> &) noexcept | template<typename _Res> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1131 |
| function_template | std::swap | void (shared_lock<_Mutex> &, shared_lock<_Mutex> &) noexcept | template<typename _Mutex> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/shared_mutex:675 |
| function_template | std::swap | void (unique_lock<_Mutex> &, unique_lock<_Mutex> &) noexcept | template<typename _Mutex> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:363 |
| function_template | std::this_thread::sleep_for | void (const chrono::duration<_Rep, _Period> &) | template<typename _Rep, typename _Period> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/thread:311 |
| function_template | std::this_thread::sleep_until | void (const chrono::time_point<_Clock, _Duration> &) | template<typename _Clock, typename _Duration> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/thread:333 |
| function_template | std::thread::thread | void (_Callable &&, _Args &&...) | template<typename _Callable, typename... _Args> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/thread:129 |
| function_template | std::timed_mutex::try_lock_for | bool (const chrono::duration<_Rep, _Period> &) | template<class _Rep, class _Period> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/mutex:206 |
| function_template | std::timed_mutex::try_lock_until | bool (const chrono::time_point<_Clock, _Duration> &) | template<class _Clock, class _Duration> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/mutex:211 |
| function_template | std::try_lock | int (_Lock1 &, _Lock2 &, _Lock3 &...) | template<typename _Lock1, typename _Lock2, typename... _Lock3> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/mutex:519 |
| function_template | std::unique_lock::try_lock_for | bool (const chrono::duration<_Rep, _Period> &) | template<typename _Rep, typename _Period> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:303 |
| function_template | std::unique_lock::try_lock_until | bool (const chrono::time_point<_Clock, _Duration> &) | template<typename _Clock, typename _Duration> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:288 |
| function_template | std::unique_lock::unique_lock<_Mutex> | void (mutex_type &, const chrono::duration<_Rep, _Period> &) | template<typename _Rep, typename _Period> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:223 |
| function_template | std::unique_lock::unique_lock<_Mutex> | void (mutex_type &, const chrono::time_point<_Clock, _Duration> &) | template<typename _Clock, typename _Duration> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:216 |
| macro | __cpp_lib_shared_timed_mutex | 201402 |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/shared_mutex:59 |
| member_function | std::condition_variable::native_handle | native_handle_type () |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/condition_variable:148 |
| member_function | std::condition_variable::notify_all | void () noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/condition_variable:89 |
| member_function | std::condition_variable::notify_one | void () noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/condition_variable:86 |
| member_function | std::condition_variable::operator= | condition_variable &(const condition_variable &) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/condition_variable:83 |
| member_function | std::condition_variable::wait | void (unique_lock<mutex> &) noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/condition_variable:92 |
| member_function | std::condition_variable_any::notify_all | void () noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/condition_variable:235 |
| member_function | std::condition_variable_any::notify_one | void () noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/condition_variable:228 |
| member_function | std::condition_variable_any::operator= | condition_variable_any &(const condition_variable_any &) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/condition_variable:225 |
| member_function | std::future::get | _Res &() |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:825 |
| member_function | std::future::get | _Res () |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:782 |
| member_function | std::future::get | void () |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:868 |
| member_function | std::future::operator= | future<_Res> &(const future<_Res> &) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:772 |
| member_function | std::future::operator= | future<_Res> &(future<_Res> &&) noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:774 |
| member_function | std::future::operator= | future<type-parameter-0-0 &> &(const future<type-parameter-0-0 &> &) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:815 |
| member_function | std::future::operator= | future<type-parameter-0-0 &> &(future<type-parameter-0-0 &> &&) noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:817 |
| member_function | std::future::operator= | future<void> &(const future<void> &) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:858 |
| member_function | std::future::operator= | future<void> &(future<void> &&) noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:860 |
| member_function | std::future::share | shared_future<_Res &> () |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:831 |
| member_function | std::future::share | shared_future<_Res> () |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:788 |
| member_function | std::future::share | shared_future<void> () |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:874 |
| member_function | std::future_error::code | const error_code &() const noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:110 |
| member_function | std::future_error::what | const char *() const noexcept |  | virtual | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:107 |
| member_function | std::hash::operator() | size_t (const thread::id &) const noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/thread:257 |
| member_function | std::lock_guard::operator= | lock_guard<_Mutex> &(const lock_guard<_Mutex> &) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:171 |
| member_function | std::mutex::lock | void () |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:101 |
| member_function | std::mutex::native_handle | native_handle_type () |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:125 |
| member_function | std::mutex::operator= | mutex &(const mutex &) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:98 |
| member_function | std::mutex::try_lock | bool () noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:111 |
| member_function | std::mutex::unlock | void () |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:118 |
| member_function | std::once_flag::operator= | once_flag &(const once_flag &) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/mutex:572 |
| member_function | std::packaged_task::get_future | future<_Res> () |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1546 |
| member_function | std::packaged_task::make_ready_at_thread_exit | void (_ArgTypes...) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1558 |
| member_function | std::packaged_task::operator() | void (_ArgTypes...) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1551 |
| member_function | std::packaged_task::operator= | packaged_task<type-parameter-0-0 (type-parameter-0-1...)> &(const packaged_task<type-parameter-0-0 (type-parameter-0-1...)> &) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1515 |
| member_function | std::packaged_task::operator= | packaged_task<type-parameter-0-0 (type-parameter-0-1...)> &(packaged_task<type-parameter-0-0 (type-parameter-0-1...)> &&) noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1530 |
| member_function | std::packaged_task::reset | void () |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1565 |
| member_function | std::packaged_task::swap | void (packaged_task<type-parameter-0-0 (type-parameter-0-1...)> &) noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1537 |
| member_function | std::packaged_task::valid | bool () const noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1541 |
| member_function | std::promise::get_future | future<_Res &> () |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1202 |
| member_function | std::promise::get_future | future<_Res> () |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1091 |
| member_function | std::promise::get_future | future<void> () |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1294 |
| member_function | std::promise::operator= | promise<_Res> &(const promise<_Res> &) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1080 |
| member_function | std::promise::operator= | promise<_Res> &(promise<_Res> &&) noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1074 |
| member_function | std::promise::operator= | promise<type-parameter-0-0 &> &(const promise<type-parameter-0-0 &> &) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1191 |
| member_function | std::promise::operator= | promise<type-parameter-0-0 &> &(promise<type-parameter-0-0 &> &&) noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1185 |
| member_function | std::promise::operator= | promise<void> &(const promise<void> &) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1283 |
| member_function | std::promise::operator= | promise<void> &(promise<void> &&) noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1277 |
| member_function | std::promise::set_exception | void (exception_ptr) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1104 |
| member_function | std::promise::set_exception | void (exception_ptr) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1211 |
| member_function | std::promise::set_exception | void (exception_ptr) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1303 |
| member_function | std::promise::set_exception_at_thread_exit | void (exception_ptr) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1122 |
| member_function | std::promise::set_exception_at_thread_exit | void (exception_ptr) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1222 |
| member_function | std::promise::set_exception_at_thread_exit | void (exception_ptr) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1311 |
| member_function | std::promise::set_value | void () |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1299 |
| member_function | std::promise::set_value | void (_Res &&) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1100 |
| member_function | std::promise::set_value | void (_Res &) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1207 |
| member_function | std::promise::set_value | void (const _Res &) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1096 |
| member_function | std::promise::set_value_at_thread_exit | void () |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1307 |
| member_function | std::promise::set_value_at_thread_exit | void (_Res &&) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1115 |
| member_function | std::promise::set_value_at_thread_exit | void (_Res &) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1215 |
| member_function | std::promise::set_value_at_thread_exit | void (const _Res &) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1108 |
| member_function | std::promise::swap | void (promise<_Res> &) noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1083 |
| member_function | std::promise::swap | void (promise<type-parameter-0-0 &> &) noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1194 |
| member_function | std::promise::swap | void (promise<void> &) noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:1286 |
| member_function | std::recursive_mutex::lock | void () |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/mutex:103 |
| member_function | std::recursive_mutex::native_handle | native_handle_type () |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/mutex:127 |
| member_function | std::recursive_mutex::operator= | recursive_mutex &(const recursive_mutex &) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/mutex:100 |
| member_function | std::recursive_mutex::try_lock | bool () noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/mutex:113 |
| member_function | std::recursive_mutex::unlock | void () |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/mutex:120 |
| member_function | std::recursive_timed_mutex::lock | void () |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/mutex:248 |
| member_function | std::recursive_timed_mutex::native_handle | native_handle_type () |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/mutex:282 |
| member_function | std::recursive_timed_mutex::operator= | recursive_timed_mutex &(const recursive_timed_mutex &) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/mutex:245 |
| member_function | std::recursive_timed_mutex::try_lock | bool () noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/mutex:258 |
| member_function | std::recursive_timed_mutex::unlock | void () |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/mutex:275 |
| member_function | std::shared_future::get | _Res &() const |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:953 |
| member_function | std::shared_future::get | const _Res &() const |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:914 |
| member_function | std::shared_future::get | void () const |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:992 |
| member_function | std::shared_future::operator= | shared_future<_Res> &(const shared_future<_Res> &) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:900 |
| member_function | std::shared_future::operator= | shared_future<_Res> &(shared_future<_Res> &&) noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:906 |
| member_function | std::shared_future::operator= | shared_future<type-parameter-0-0 &> &(const shared_future<type-parameter-0-0 &> &) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:939 |
| member_function | std::shared_future::operator= | shared_future<type-parameter-0-0 &> &(shared_future<type-parameter-0-0 &> &&) noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:945 |
| member_function | std::shared_future::operator= | shared_future<void> &(const shared_future<void> &) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:978 |
| member_function | std::shared_future::operator= | shared_future<void> &(shared_future<void> &&) noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:984 |
| member_function | std::shared_lock::lock | void () |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/shared_mutex:595 |
| member_function | std::shared_lock::mutex | mutex_type *() const noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/shared_mutex:656 |
| member_function | std::shared_lock::operator= | shared_lock<_Mutex> &(const shared_lock<_Mutex> &) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/shared_mutex:582 |
| member_function | std::shared_lock::operator= | shared_lock<_Mutex> &(shared_lock<_Mutex> &&) noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/shared_mutex:588 |
| member_function | std::shared_lock::owns_lock | bool () const noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/shared_mutex:652 |
| member_function | std::shared_lock::release | mutex_type *() noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/shared_mutex:644 |
| member_function | std::shared_lock::swap | void (shared_lock<_Mutex> &) noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/shared_mutex:637 |
| member_function | std::shared_lock::try_lock | bool () |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/shared_mutex:603 |
| member_function | std::shared_lock::unlock | void () |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/shared_mutex:626 |
| member_function | std::shared_timed_mutex::lock | void () |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/shared_mutex:378 |
| member_function | std::shared_timed_mutex::lock_shared | void () |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/shared_mutex:391 |
| member_function | std::shared_timed_mutex::operator= | shared_timed_mutex &(const shared_timed_mutex &) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/shared_mutex:374 |
| member_function | std::shared_timed_mutex::try_lock | bool () |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/shared_mutex:379 |
| member_function | std::shared_timed_mutex::try_lock_shared | bool () |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/shared_mutex:392 |
| member_function | std::shared_timed_mutex::unlock | void () |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/shared_mutex:380 |
| member_function | std::shared_timed_mutex::unlock_shared | void () |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/shared_mutex:393 |
| member_function | std::thread::detach | void () |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/thread:171 |
| member_function | std::thread::get_id | thread::id () const noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/thread:174 |
| member_function | std::thread::hardware_concurrency | unsigned int () noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/thread:185 |
| member_function | std::thread::join | void () |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/thread:168 |
| member_function | std::thread::joinable | bool () const noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/thread:164 |
| member_function | std::thread::native_handle | native_handle_type () |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/thread:180 |
| member_function | std::thread::operator= | thread &(const thread &) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/thread:149 |
| member_function | std::thread::operator= | thread &(thread &&) noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/thread:151 |
| member_function | std::thread::swap | void (thread &) noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/thread:160 |
| member_function | std::timed_mutex::lock | void () |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/mutex:188 |
| member_function | std::timed_mutex::native_handle | native_handle_type () |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/mutex:222 |
| member_function | std::timed_mutex::operator= | timed_mutex &(const timed_mutex &) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/mutex:185 |
| member_function | std::timed_mutex::try_lock | bool () noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/mutex:198 |
| member_function | std::timed_mutex::unlock | void () |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/mutex:215 |
| member_function | std::unique_lock::lock | void () |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:259 |
| member_function | std::unique_lock::mutex | mutex_type *() const noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:352 |
| member_function | std::unique_lock::operator= | unique_lock<_Mutex> &(const unique_lock<_Mutex> &) |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:236 |
| member_function | std::unique_lock::operator= | unique_lock<_Mutex> &(unique_lock<_Mutex> &&) noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:245 |
| member_function | std::unique_lock::owns_lock | bool () const noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:345 |
| member_function | std::unique_lock::release | mutex_type *() noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:336 |
| member_function | std::unique_lock::swap | void (unique_lock<_Mutex> &) noexcept |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:329 |
| member_function | std::unique_lock::try_lock | bool () |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:273 |
| member_function | std::unique_lock::unlock | void () |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:317 |
| namespace | std::this_thread |  |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/thread:277 |
| struct | std::adopt_lock_t |  |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:139 |
| struct | std::defer_lock_t |  |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:132 |
| struct | std::hash |  |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/thread:253 |
| struct | std::is_error_code_enum |  |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/future:75 |
| struct | std::once_flag |  | template<typename _Callable, typename... _Args> |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/mutex:559 |
| struct | std::try_to_lock_t |  |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:135 |
| type_alias | std::condition_variable::native_handle_type |  |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/condition_variable:77 |
| type_alias | std::lock_guard::mutex_type |  |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:159 |
| type_alias | std::mutex::native_handle_type |  |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:89 |
| type_alias | std::recursive_mutex::native_handle_type |  |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/mutex:94 |
| type_alias | std::recursive_timed_mutex::native_handle_type |  |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/mutex:239 |
| type_alias | std::shared_lock::mutex_type |  |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/shared_mutex:546 |
| type_alias | std::thread::native_handle_type |  |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/thread:73 |
| type_alias | std::timed_mutex::native_handle_type |  |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/mutex:179 |
| type_alias | std::unique_lock::mutex_type |  |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:188 |
| variable | std::adopt_lock |  |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:148 |
| variable | std::defer_lock |  |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:142 |
| variable | std::try_to_lock |  |  |  | thread, mutex, condition_variable, future, shared_mutex | third_party/gcc-6.4/include/c++/6/bits/std_mutex.h:145 |
