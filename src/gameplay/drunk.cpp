#include "gameplay/drunk.h"

#include <algorithm>
#include <atomic>
#include <cstring>
#include <random>
#include <string>
#include <vector>

namespace
{
	// The functions of the sound library that the game has loaded. Handles are numbers that the library checks,
	// invalid ones only return an error.
	using handle = void *;
	constexpr int result_ok = 0;
	constexpr int stop_immediately = 1;
	constexpr unsigned int sound_played = 0x2000;
	constexpr unsigned int sound_stopped = 0x4000;

	struct vector
	{
		float x, y, z;
	};

	struct attributes_3d
	{
		vector position;
		vector velocity;
		vector forward;
		vector up;
	};

	struct event_id
	{
		unsigned int data1;
		unsigned short data2;
		unsigned short data3;
		unsigned char data4[8];
	};

	using sound_callback = int(__stdcall *)(unsigned int, handle, void *);

	struct sound_library
	{
		int(__stdcall *get_event)(handle, const event_id *, handle *);
		int(__stdcall *get_listener)(handle, int, attributes_3d *, vector *);
		int(__stdcall *flush)(handle);
		int(__stdcall *create)(handle, handle *);
		int(__stdcall *get_instances)(handle, handle *, int, int *);
		int(__stdcall *set_parameter)(handle, const char *, float, int);
		int(__stdcall *get_attributes)(handle, attributes_3d *);
		int(__stdcall *set_attributes)(handle, const attributes_3d *);
		int(__stdcall *get_volume)(handle, float *, float *);
		int(__stdcall *set_volume)(handle, float);
		int(__stdcall *set_paused)(handle, int);
		int(__stdcall *get_user_data)(handle, void **);
		int(__stdcall *set_user_data)(handle, void *);
		int(__stdcall *set_callback)(handle, sound_callback, unsigned int);
		int(__stdcall *start)(handle);
		int(__stdcall *stop)(handle, int);
		int(__stdcall *release)(handle);
		int(__stdcall *get_name)(handle, char *, int);
	};

	// event:/passengers/people_inside. It is part of the DLC for buses.
	constexpr event_id people_event = {0x1e26df68, 0x6166, 0x4bef, {0x98, 0xe9, 0x90, 0x54, 0xbf, 0xf5, 0x18, 0xf4}};
	// The same for a double-decker: event:/passengers/people_inside_dd.
	constexpr event_id double_decker_event = {0x51cc0cbf, 0x87db, 0x42c9, {0x9b, 0x5d, 0xdc, 0x05, 0xf0, 0x5c, 0x12, 0x35}};

	enum group : unsigned int
	{
		group_noise = 1,
		group_rattle = 2,
		group_radio = 4,
		group_phone = 8,
		group_snore = 16,
		group_talk = 32,
		group_scream = 64,
		// Belongs to the bus, and always plays at the speed that some of the voices need.
		group_suspension = 128,
		group_other = 256
	};

	struct sound_group
	{
		const char *prefix;
		unsigned int group;
	};

	constexpr sound_group sound_groups[] = {{"noise_coach", group_noise}, {"passenger_sfx_rattle", group_rattle},
		{"gas_radio_", group_radio}, {"sfx_phone_ring", group_phone}, {"passenger_ivan_snore", group_snore},
		{"pasazer_man_", group_talk}, {"raul_pim_passenger", group_talk}, {"passenger_girls_casual", group_talk},
		{"passengers_girls_night_casual", group_talk}, {"red_passenger", group_scream}, {"red_man", group_scream},
		{"bus_suspension", group_suspension}};

	// What an instance plays: the parameters that trigger it, how long it may last and the pause after it in seconds.
	struct part
	{
		unsigned int wanted;
		float crash;
		float passengers;
		float speed;
		double duration;
		double shortest_pause;
		double longest_pause;
	};

	constexpr part noise = {group_noise, 0.97f, 0.5f, 0, 5, 0.1, 1.5};
	constexpr part rattle = {group_rattle, 0, 3, 0, 6, 0.1, 1.5};
	constexpr part radio = {group_radio, 0, 5, 0, 40, 0.5, 4};
	constexpr part talk = {group_talk, 0, 20, 0, 15, 1, 6};
	// Some voices only talk at a high speed during the day. It is the speed of the instance, not of the bus.
	constexpr part fast_talk = {group_talk, 0, 0.9f, 36, 8, 8, 20};
	constexpr part phone = {group_phone, 0, 2, 0, 10, 20, 45};
	constexpr part snore = {group_snore, 0, 20, 0, 12, 25, 60};
	constexpr part scream = {group_scream, 0.7f, 10, 0, 1.5, 15, 40};
	constexpr part parts[] = {noise, noise, noise, rattle, rattle, rattle, radio, radio, talk, talk, talk, fast_talk, phone,
		snore, scream};
	constexpr int part_count = sizeof(parts) / sizeof(parts[0]);
	// The strong level has two instances of each part.
	constexpr int highest_voices = 2 * part_count;

	// The event selects its sounds at random whenever the parameters reach their ranges. The instance is silent until it
	// has selected the wanted ones.
	constexpr double trigger_time = 0.1;
	constexpr double reset_time = 0.1;
	// All sounds of a selection start together, but they are reported one after the other.
	constexpr double decision_time = 0.02;
	constexpr double fade_time = 0.3;
	// Some sounds only exist during the day or at night.
	constexpr int highest_attempts = 100;
	constexpr double retry_time = 1;

	enum class phase
	{
		waiting,
		triggered,
		playing,
		fading
	};

	struct voice
	{
		handle instance = nullptr;
		phase state = phase::waiting;
		// When the phase has started, and when the waiting ends.
		double since = 0;
		double until = 0;
		double heard_since = 0;
		int attempts = 0;
	};

	const game_memory::addresses *memory = nullptr;
	bool supported = false;
	sound_library library{};
	handle sound_system = nullptr;
	handle descriptions[2]{};
	voice voices[highest_voices];
	// Written by the thread of the sound library: the groups that were selected, and the number of sounds.
	std::atomic<unsigned int> heard[highest_voices];
	std::atomic<int> sounding[highest_voices];
	int created = 0;
	bool instances_paused = false;
	// Seconds, without the time in which the game is paused.
	double now = 0;
	double next_try = 0;
	ULONGLONG last_update = 0;
	std::mt19937 random_numbers;

	template <typename function>
	bool load(const HMODULE module, const char *const name, function &target)
	{
		target = reinterpret_cast<function>(GetProcAddress(module, name));
		return target != nullptr;
	}

	bool load_library()
	{
		const HMODULE studio = GetModuleHandleW(L"fmodstudio.dll");
		const HMODULE core = GetModuleHandleW(L"fmod.dll");
		return studio && core && load(studio, "FMOD_Studio_System_GetEventByID", library.get_event)
			&& load(studio, "FMOD_Studio_System_GetListenerAttributes", library.get_listener)
			&& load(studio, "FMOD_Studio_System_FlushCommands", library.flush)
			&& load(studio, "FMOD_Studio_EventDescription_CreateInstance", library.create)
			&& load(studio, "FMOD_Studio_EventDescription_GetInstanceList", library.get_instances)
			&& load(studio, "FMOD_Studio_EventInstance_SetParameterByName", library.set_parameter)
			&& load(studio, "FMOD_Studio_EventInstance_Get3DAttributes", library.get_attributes)
			&& load(studio, "FMOD_Studio_EventInstance_Set3DAttributes", library.set_attributes)
			&& load(studio, "FMOD_Studio_EventInstance_GetVolume", library.get_volume)
			&& load(studio, "FMOD_Studio_EventInstance_SetVolume", library.set_volume)
			&& load(studio, "FMOD_Studio_EventInstance_SetPaused", library.set_paused)
			&& load(studio, "FMOD_Studio_EventInstance_GetUserData", library.get_user_data)
			&& load(studio, "FMOD_Studio_EventInstance_SetUserData", library.set_user_data)
			&& load(studio, "FMOD_Studio_EventInstance_SetCallback", library.set_callback)
			&& load(studio, "FMOD_Studio_EventInstance_Start", library.start)
			&& load(studio, "FMOD_Studio_EventInstance_Stop", library.stop)
			&& load(studio, "FMOD_Studio_EventInstance_Release", library.release)
			&& load(core, "FMOD_Sound_GetName", library.get_name);
	}

	unsigned int find_group(const char *const name)
	{
		for (const sound_group &entry : sound_groups)
		{
			if (std::strncmp(name, entry.prefix, std::strlen(entry.prefix)) == 0)
			{
				return entry.group;
			}
		}
		return group_other;
	}

	// Called by the thread of the sound library.
	int __stdcall handle_sound(const unsigned int type, const handle instance, void *const sound)
	{
		void *data = nullptr;
		if (library.get_user_data(instance, &data) != result_ok)
		{
			return result_ok;
		}
		// Starts at 1, so that it differs from an instance without data.
		const auto index = reinterpret_cast<std::uintptr_t>(data) - 1;
		if (index >= highest_voices)
		{
			return result_ok;
		}
		if (type == sound_played)
		{
			char name[128]{};
			library.get_name(sound, name, sizeof(name));
			++sounding[index];
			heard[index] |= find_group(name);
		}
		else if (type == sound_stopped)
		{
			--sounding[index];
		}
		return result_ok;
	}

	double random_time(const double lowest, const double highest)
	{
		return std::uniform_real_distribution<double>(lowest, highest)(random_numbers);
	}

	void set_parameters(const voice &target, const float crash, const float passengers)
	{
		library.set_parameter(target.instance, "crash", crash, 0);
		library.set_parameter(target.instance, "passengers", passengers, 0);
	}

	void change_phase(voice &target, const phase state)
	{
		target.state = state;
		target.since = now;
	}

	// Ends all sounds of the instance.
	void wait(voice &target, const double duration)
	{
		library.set_volume(target.instance, 0);
		set_parameters(target, 0, 0);
		change_phase(target, phase::waiting);
		target.until = now + duration;
	}

	// Keeps the first instances.
	void remove_instances(const int kept = 0)
	{
		for (int index = kept; index < created; ++index)
		{
			voice &target = voices[index];
			if (target.instance)
			{
				library.set_callback(target.instance, nullptr, 0);
				library.stop(target.instance, stop_immediately);
				library.release(target.instance);
			}
			target = voice();
		}
		created = (std::min)(created, kept);
	}

	// Adds the missing instances. Fails while the sounds of the DLC for buses are not loaded.
	bool create_instances(const int count)
	{
		if (now < next_try)
		{
			return false;
		}
		next_try = now + retry_time;
		descriptions[0] = descriptions[1] = nullptr;
		library.get_event(sound_system, &double_decker_event, &descriptions[1]);
		if (library.get_event(sound_system, &people_event, &descriptions[0]) != result_ok)
		{
			return false;
		}
		while (created < count)
		{
			const int index = created++;
			voice &target = voices[index];
			heard[index] = 0;
			sounding[index] = 0;
			if (library.create(descriptions[0], &target.instance) != result_ok)
			{
				target.instance = nullptr;
				next_try = now + retry_time;
				remove_instances();
				return false;
			}
			library.set_user_data(target.instance, reinterpret_cast<void *>(static_cast<std::uintptr_t>(index + 1)));
			library.set_callback(target.instance, handle_sound, sound_played | sound_stopped);
			library.set_parameter(target.instance, "discomfort", 0, 0);
			library.set_parameter(target.instance, "satisfaction", 0.5f, 0);
			// They do not start all at once.
			wait(target, random_time(0.2, (std::min)(parts[index % part_count].longest_pause, 5.0)));
			library.start(target.instance);
		}
		return true;
	}

	bool is_own(const handle instance)
	{
		return std::any_of(std::begin(voices), std::end(voices), [instance](const voice &target)
		{
			return target.instance == instance;
		});
	}

	// The passengers are where the game plays its own sounds for them, with the same volume, or at the camera.
	bool find_place(attributes_3d &place, float &volume)
	{
		for (const handle description : descriptions)
		{
			handle instances[64]{};
			int count = 0;
			if (!description || library.get_instances(description, instances, 64, &count) != result_ok)
			{
				continue;
			}
			for (int index = 0; index < (std::min)(count, 64); ++index)
			{
				float final_volume = 0;
				if (!is_own(instances[index]) && library.get_attributes(instances[index], &place) == result_ok
					&& library.get_volume(instances[index], &volume, &final_volume) == result_ok)
				{
					return true;
				}
			}
		}
		volume = 1;
		return library.get_listener(sound_system, 0, &place, nullptr) == result_ok;
	}

	void update_voice(const int index, const bool moving, const float volume)
	{
		voice &target = voices[index];
		const part &own = parts[index % part_count];
		const unsigned int forbidden = group_other | (moving ? 0u : group_scream);
		const unsigned int groups = heard[index];
		const double elapsed = now - target.since;
		switch (target.state)
		{
		case phase::waiting:
			if (now >= target.until && !(own.wanted & forbidden))
			{
				heard[index] = 0;
				target.heard_since = 0;
				++target.attempts;
				set_parameters(target, own.crash, own.passengers);
				change_phase(target, phase::triggered);
			}
			break;
		case phase::triggered:
			if (groups && target.heard_since == 0)
			{
				target.heard_since = now;
			}
			if (groups & (forbidden | group_suspension) || (elapsed >= trigger_time && !(groups & own.wanted)))
			{
				const bool give_up = target.attempts >= highest_attempts;
				target.attempts = give_up ? 0 : target.attempts;
				wait(target, give_up ? random_time(own.shortest_pause, own.longest_pause) + reset_time : reset_time);
			}
			else if (groups & own.wanted && now - target.heard_since >= decision_time)
			{
				target.attempts = 0;
				library.set_volume(target.instance, volume);
				change_phase(target, phase::playing);
			}
			break;
		case phase::playing:
			library.set_volume(target.instance, volume);
			if (elapsed >= own.duration || groups & forbidden)
			{
				change_phase(target, phase::fading);
			}
			else if (sounding[index] <= 0)
			{
				wait(target, random_time(own.shortest_pause, own.longest_pause));
			}
			break;
		case phase::fading:
			if (elapsed >= fade_time)
			{
				wait(target, random_time(own.shortest_pause, own.longest_pause));
			}
			else
			{
				library.set_volume(target.instance, volume * static_cast<float>(1 - elapsed / fade_time));
			}
			break;
		}
	}
}

namespace drunk
{
	void initialize(const game_memory::addresses &source, const bool is_supported)
	{
		memory = &source;
		supported = is_supported && load_library();
		sound_system = nullptr;
		created = 0;
		instances_paused = false;
		now = 0;
		next_try = 0;
		last_update = GetTickCount64();
		random_numbers.seed(static_cast<unsigned int>(last_update));
	}

	void shutdown()
	{
		if (created && game_memory::sound_system(*memory) == sound_system)
		{
			remove_instances();
			// The library must not call the plugin anymore once it is unloaded.
			library.flush(sound_system);
		}
		supported = false;
	}

	bool is_supported()
	{
		return supported;
	}

	void update(const settings::drunk_level level, const bool moving, const bool paused)
	{
		if (!supported)
		{
			return;
		}
		const ULONGLONG time = GetTickCount64();
		const double elapsed = (std::min)((time - last_update) / 1000.0, 0.25);
		last_update = time;
		const handle current_system = game_memory::sound_system(*memory);
		if (current_system != sound_system)
		{
			// The instances were removed together with their system.
			for (voice &target : voices)
			{
				target = voice();
			}
			created = 0;
			sound_system = current_system;
		}
		const int count = !sound_system || level == settings::drunk_level::off ? 0
			: level == settings::drunk_level::medium ? part_count : highest_voices;
		if (created > count)
		{
			remove_instances(count);
		}
		if (count == 0)
		{
			instances_paused = false;
			return;
		}
		if (paused != instances_paused)
		{
			for (int index = 0; index < created; ++index)
			{
				library.set_paused(voices[index].instance, paused);
			}
			instances_paused = paused;
		}
		if (paused)
		{
			return;
		}
		now += elapsed;
		if (created < count && !create_instances(count))
		{
			return;
		}
		attributes_3d place{};
		float volume = 1;
		if (!find_place(place, volume))
		{
			return;
		}
		for (int index = 0; index < created; ++index)
		{
			// The parameter for the speed follows the velocity.
			place.velocity = {parts[index % part_count].speed, 0, 0};
			if (library.set_attributes(voices[index].instance, &place) != result_ok)
			{
				// The game has unloaded the sounds.
				remove_instances();
				next_try = now + retry_time;
				return;
			}
			update_voice(index, moving, volume);
		}
	}
}
