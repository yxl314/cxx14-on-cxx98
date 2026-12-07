/* ===========================================================================
 * Phase 2 集成测试 · 日常调用线 9：typeindex + unordered 容器
 *
 * 真实场景：插件注册表/工厂——以 type_index 为键登记工厂对象，按类型创建
 * 实例、按类型名查找、动态转换校验。调用链跨 5 个模块：
 *   typeindex（type_index/hash_code/before/type_info） + container（map/
 *   unordered_map） + functional（function 存工厂） + smart_ptr（shared_ptr
 *   实例生命周期） + type_traits（is_base_of/is_same 插件约束）
 * 黑盒：只 include 伞头（含宿主 <typeinfo> 用于 typeid）。
 * =========================================================================== */

#include <cxx14/cxx14.hpp>

#include <gtest/gtest.h>

#include <string>
#include <typeinfo>

namespace
{

struct Plugin
{
	virtual ~Plugin() {}
	virtual const char *kind() const { return "plugin"; }
	virtual int version() const { return 0; }
};

struct AudioPlugin : Plugin
{
	static int instances;
	AudioPlugin() { ++instances; }
	~AudioPlugin() { --instances; }
	const char *kind() const { return "audio"; }
	int version() const { return 1; }
};
int AudioPlugin::instances = 0;

struct VideoPlugin : Plugin
{
	static int instances;
	VideoPlugin() { ++instances; }
	~VideoPlugin() { --instances; }
	const char *kind() const { return "video"; }
	int version() const { return 2; }
};
int VideoPlugin::instances = 0;

/* 工厂函子（function<shared_ptr<Plugin>()> 的填充物）。 */
struct MakeAudio
{
	cxx14::shared_ptr<Plugin> operator()() const
	{
		return cxx14::shared_ptr<Plugin>(new AudioPlugin());
	}
};

struct MakeVideo
{
	cxx14::shared_ptr<Plugin> operator()() const
	{
		return cxx14::shared_ptr<Plugin>(new VideoPlugin());
	}
};

} // namespace

TEST(IntegrationTypeindexRegistry, TypeIndexIdentityAndOrdering)
{
	cxx14::type_index audio(typeid(AudioPlugin));
	cxx14::type_index audio2(typeid(AudioPlugin));
	cxx14::type_index video(typeid(VideoPlugin));

	EXPECT_TRUE(audio == audio2);
	EXPECT_FALSE(audio == video);
	EXPECT_TRUE(audio != video);
	EXPECT_EQ(audio.hash_code(), audio2.hash_code());
	EXPECT_FALSE(audio < audio2);
	EXPECT_TRUE((audio < video) || (video < audio)); /* 严格弱序 */
	EXPECT_TRUE((audio <= audio2) && (audio >= audio2));
	EXPECT_TRUE((audio < video) == (video > audio));

	/* type_index 可作有序容器键。 */
	cxx14::map<cxx14::type_index, std::string> names;
	names[audio] = "audio";
	names[video] = "video";
	EXPECT_EQ(2u, names.size());
	EXPECT_EQ("audio", names[audio]);
	EXPECT_EQ("video", names[video]);
	EXPECT_TRUE(names.find(audio) != names.end());
	EXPECT_TRUE(names.find(cxx14::type_index(typeid(Plugin))) == names.end());
}

TEST(IntegrationTypeindexRegistry, FactoryRegistryWithFunction)
{
	/* type_index -> function<shared_ptr<Plugin>()> 工厂注册表。 */
	typedef cxx14::map<cxx14::type_index, cxx14::function<cxx14::shared_ptr<Plugin>()> > FactoryMap;
	FactoryMap factories;
	factories[cxx14::type_index(typeid(AudioPlugin))] = MakeAudio();
	factories[cxx14::type_index(typeid(VideoPlugin))] = MakeVideo();
	EXPECT_EQ(2u, factories.size());

	cxx14::shared_ptr<Plugin> a = factories[cxx14::type_index(typeid(AudioPlugin))]();
	ASSERT_TRUE(a.get() != 0);
	EXPECT_EQ("audio", std::string(a->kind()));
	EXPECT_EQ(1, a->version());
	EXPECT_EQ(1, AudioPlugin::instances);

	cxx14::shared_ptr<Plugin> v = factories[cxx14::type_index(typeid(VideoPlugin))]();
	EXPECT_EQ("video", std::string(v->kind()));
	EXPECT_EQ(2, v->version());
	EXPECT_EQ(1, VideoPlugin::instances);

	/* 动态转换校验真实类型（工厂产物）。 */
	AudioPlugin *raw_audio = dynamic_cast<AudioPlugin *>(a.get());
	EXPECT_TRUE(raw_audio != 0);
	EXPECT_TRUE(dynamic_cast<VideoPlugin *>(a.get()) == 0);
	EXPECT_EQ(1, a.use_count());

	/* 类型约束（type_traits）：插件必须派生自 Plugin。 */
	EXPECT_TRUE((!!cxx14::is_base_of<Plugin, AudioPlugin>::value));
	EXPECT_FALSE((!!cxx14::is_base_of<AudioPlugin, Plugin>::value));

	/* 实例计数随 shared_ptr 释放归零。 */
	a.reset();
	v.reset();
	EXPECT_EQ(0, AudioPlugin::instances);
	EXPECT_EQ(0, VideoPlugin::instances);
}

TEST(IntegrationTypeindexRegistry, UnorderedContainerWithTypeIndexKey)
{
	/* unordered_map + 自定义 hash（type_index::hash_code）——跨 container/typeindex。 */
	typedef cxx14::unordered_map<cxx14::type_index, int, cxx14::hash<cxx14::type_index> > Counters;
	Counters counts;
	counts[cxx14::type_index(typeid(AudioPlugin))] = 10;
	counts[cxx14::type_index(typeid(VideoPlugin))] = 20;
	counts[cxx14::type_index(typeid(Plugin))] = 30;
	ASSERT_EQ(3u, counts.size());
	EXPECT_EQ(10, counts[cxx14::type_index(typeid(AudioPlugin))]);
	EXPECT_EQ(20, counts[cxx14::type_index(typeid(VideoPlugin))]);
	EXPECT_EQ(30, counts[cxx14::type_index(typeid(Plugin))]);

	/* 按类型名查表（type_index -> 名字 -> 反查）使用 find + erase。 */
	Counters::iterator it = counts.find(cxx14::type_index(typeid(VideoPlugin)));
	ASSERT_TRUE(it != counts.end());
	EXPECT_EQ(20, it->second);
	counts.erase(it);
	EXPECT_EQ(2u, counts.size());
	EXPECT_TRUE(counts.find(cxx14::type_index(typeid(VideoPlugin))) == counts.end());
}
