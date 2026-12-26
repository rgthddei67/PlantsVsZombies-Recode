#include "../Game/AudioSystem.h"
#include "../Game/AdaptiveMusicPlayer.h"
#include "../ResourceManager.h"
#include "../Logger.h"
#include <algorithm>

namespace
{
	constexpr int kMixerChannelCount = 128; // 一次性音效与循环环境声共用的 SDL_mixer 声道总数
	std::unordered_map<std::string, int> gSoundPlayRequestCounts;

	/** 判断声道当前播放的资源是否仍是预期循环，避免仅凭声道编号操作已复用的音效。 */
	bool ChannelOwnsChunk(int channel, Mix_Chunk* chunk)
	{
		return channel >= 0 && chunk && Mix_Playing(channel) != 0
			&& Mix_GetChunk(channel) == chunk;
	}

	float musicSceneGain = 1.0f; // 当前场景音乐增益，1 为玩家设置原值

	/** SDL_mixer 会跨播放保留声道音量；回收低音量环境声道时必须恢复默认值。 */
	void ResetChannelVolume(int channel)
	{
		if (channel >= 0) Mix_Volume(channel, MIX_MAX_VOLUME);
	}

	/** 仅在旧循环声道已释放或仍属于旧资源时复位，不能覆盖刚复用该编号的新循环音量。 */
	void ResetReleasedLoopChannelVolume(int channel, Mix_Chunk* expectedChunk)
	{
		if (channel >= 0 && (Mix_Playing(channel) == 0 || Mix_GetChunk(channel) == expectedChunk)) {
			ResetChannelVolume(channel);
		}
	}

	AdaptiveMusicTune GetAdaptiveTune(const std::string& musicKey)
	{
		if (musicKey == ResourceKeys::Music::MUSIC_DAY) return AdaptiveMusicTune::DAY;
		if (musicKey == ResourceKeys::Music::MUSIC_NIGHT) return AdaptiveMusicTune::NIGHT;
		if (musicKey == ResourceKeys::Music::MUSIC_POOL) return AdaptiveMusicTune::POOL;
		if (musicKey == ResourceKeys::Music::MUSIC_FOG) return AdaptiveMusicTune::FOG;
		if (musicKey == ResourceKeys::Music::MUSIC_ROOF) return AdaptiveMusicTune::ROOF;
		return AdaptiveMusicTune::NONE;
	}
}

float AudioSystem::masterVolume = 1.0f;
float AudioSystem::soundVolume = 0.5f;
float AudioSystem::musicVolume = 0.5f;
std::unordered_map<std::string, float> AudioSystem::soundVolumes;
std::unordered_map<std::string, AudioSystem::LoopingSoundState> AudioSystem::loopingSounds;

bool AudioSystem::Initialize()
{
	gSoundPlayRequestCounts.clear();
	if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) < 0)
	{
		LOG_ERROR("AudioSystem") << "音频初始化失败: " << Mix_GetError();
		return false;
	}

	Mix_AllocateChannels(kMixerChannelCount);
	return true;
}

void AudioSystem::Shutdown() {
	AdaptiveMusicPlayer::GetInstance().Shutdown();
	Mix_HaltChannel(-1);
	Mix_HaltMusic();

	int maxWait = 100;
	while (Mix_Playing(-1) && maxWait-- > 0) {
		SDL_Delay(1);
	}

	soundVolumes.clear();
	loopingSounds.clear();
	gSoundPlayRequestCounts.clear();
	Mix_CloseAudio();
}

// 总音量控制
void AudioSystem::SetMasterVolume(float volume)
{
	masterVolume = std::clamp(volume, 0.0f, 1.0f);
	UpdateVolume();
}

float AudioSystem::GetMasterVolume()
{
	return masterVolume;
}

// 音效音量控制
void AudioSystem::SetSoundVolume(float volume)
{
	soundVolume = std::clamp(volume, 0.0f, 1.0f);
	UpdateVolume();
}

float AudioSystem::GetSoundVolume()
{
	return soundVolume;
}

// 音乐音量控制
void AudioSystem::SetMusicVolume(float volume)
{
	musicVolume = std::clamp(volume, 0.0f, 1.0f);
	UpdateVolume();
}

float AudioSystem::GetMusicVolume()
{
	return musicVolume;
}

// 单独音效音量控制
void AudioSystem::SetSoundVolume(const std::string& soundKey, float volume)
{
	soundVolumes[soundKey] = std::clamp(volume, 0.0f, 1.0f);

	// 立即更新该音效的音量（如果正在播放）
	// 这里可以扩展为更新正在播放的音效
}

float AudioSystem::GetSoundVolume(const std::string& soundKey)
{
	auto it = soundVolumes.find(soundKey);
	if (it != soundVolumes.end())
	{
		return it->second;
	}
	return 1.0f; // 默认音量
}

// 播放音效
void AudioSystem::PlaySound(const std::string& soundKey, int loops)
{
	++gSoundPlayRequestCounts[soundKey];
	if (!IsAudioAvailable()) return;

	Mix_Chunk* sound = ResourceManager::GetInstance().GetSound(soundKey);
	if (sound)
	{
		// 使用预设的音量设置
		float individualVolume = GetSoundVolume(soundKey);
		int finalVolume = static_cast<int>(MIX_MAX_VOLUME * masterVolume * soundVolume * individualVolume);

		Mix_VolumeChunk(sound, finalVolume);
		const int channel = Mix_PlayChannel(-1, sound, loops);
		// 普通音效可能复用过低音量循环声道；Chunk 音量之外还要清掉声道级残留。
		ResetChannelVolume(channel);
	}
}

// 指定播放音量
void AudioSystem::PlaySound(const std::string& soundKey, float volume, int loops)
{
	++gSoundPlayRequestCounts[soundKey];
	if (!IsAudioAvailable()) return;

	Mix_Chunk* sound = ResourceManager::GetInstance().GetSound(soundKey);
	if (sound)
	{
		// 使用指定的音量，覆盖预设设置
		volume = std::clamp(volume, 0.0f, 1.0f);
		int finalVolume = static_cast<int>(MIX_MAX_VOLUME * masterVolume * soundVolume * volume);

		Mix_VolumeChunk(sound, finalVolume);
		const int channel = Mix_PlayChannel(-1, sound, loops);
		ResetChannelVolume(channel);
	}
}

// 指定播放音量和声道
void AudioSystem::PlaySound(const std::string& soundKey, float volume, int loops, int channel)
{
	++gSoundPlayRequestCounts[soundKey];
	if (!IsAudioAvailable()) return;

	Mix_Chunk* sound = ResourceManager::GetInstance().GetSound(soundKey);
	if (sound)
	{
		volume = std::clamp(volume, 0.0f, 1.0f);
		int finalVolume = static_cast<int>(MIX_MAX_VOLUME * masterVolume * soundVolume * volume);

		Mix_VolumeChunk(sound, finalVolume);

		const int playedChannel = Mix_PlayChannel(channel, sound, loops);
		ResetChannelVolume(playedChannel);
	}
}

void AudioSystem::StopSound(const std::string& soundKey)
{
	if (!IsAudioAvailable()) return;
	Mix_Chunk* sound = ResourceManager::GetInstance().GetSound(soundKey);
	if (!sound) return;

	// 普通一次性音效不独占固定声道；按实际 Chunk 匹配，不能误停随后复用同编号的其他声音。
	for (int channel = 0; channel < kMixerChannelCount; ++channel) {
		if (!ChannelOwnsChunk(channel, sound)) continue;
		Mix_HaltChannel(channel);
		ResetChannelVolume(channel);
	}
}

/** 只发布后台预构建请求；菜单等非关卡 key 不改变当前准备状态。 */
void AudioSystem::PrepareMusic(const std::string& musicKey)
{
	if (!IsAudioAvailable()) return;
	const AdaptiveMusicTune tune = GetAdaptiveTune(musicKey);
	if (tune != AdaptiveMusicTune::NONE) {
		AdaptiveMusicPlayer::GetInstance().Prepare(tune);
	}
}

// 播放音乐（带音量控制）
void AudioSystem::PlayMusic(const std::string& musicKey, int loops, float sceneGain)
{
	musicSceneGain = std::clamp(sceneGain, 0.0f, 1.0f);
	if (!IsAudioAvailable()) return;

	auto& adaptiveMusic = AdaptiveMusicPlayer::GetInstance();
	const AdaptiveMusicTune tune = GetAdaptiveTune(musicKey);
	if (tune != AdaptiveMusicTune::NONE)
	{
		adaptiveMusic.SetVolume(masterVolume * musicVolume * musicSceneGain);
		if (adaptiveMusic.Play(tune)) return;
	}
	else
	{
		// 菜单/选卡音乐明确取消“准备完成后接管”请求；后台缓存本身可留给随后关卡复用。
		adaptiveMusic.Stop();
	}

	// 关卡预构建尚未完成或失败时先播放现有 OGG；成功结果会由 Board::Update 接管。
	Mix_Music* music = ResourceManager::GetInstance().GetMusic(musicKey);
	if (music)
	{
		// 计算最终音量：主音量 × 音乐音量
		int finalVolume = static_cast<int>(MIX_MAX_VOLUME * masterVolume * musicVolume * musicSceneGain);

		Mix_VolumeMusic(finalVolume);
		Mix_PlayMusic(music, loops);
	}
}

float AudioSystem::GetMusicSceneGain()
{
	return musicSceneGain;
}

void AudioSystem::SetMusicSceneGain(float gain)
{
	gain = std::clamp(gain, 0.0f, 1.0f);
	if (musicSceneGain == gain) return;
	musicSceneGain = gain;
	if (!IsAudioAvailable()) return;
	const float volume = masterVolume * musicVolume * gain;
	AdaptiveMusicPlayer::GetInstance().SetVolume(volume);
	Mix_VolumeMusic(static_cast<int>(MIX_MAX_VOLUME * volume));
}

void AudioSystem::StopMusic()
{
	if (IsAudioAvailable())
	{
		AdaptiveMusicPlayer::GetInstance().Stop();
		Mix_HaltMusic();
	}
}

void AudioSystem::PauseMusic()
{
	if (IsAudioAvailable())
	{
		auto& adaptiveMusic = AdaptiveMusicPlayer::GetInstance();
		if (adaptiveMusic.IsPlaying()) adaptiveMusic.Pause(true);
		else Mix_PauseMusic();
	}
}

void AudioSystem::ResumeMusic()
{
	if (IsAudioAvailable())
	{
		auto& adaptiveMusic = AdaptiveMusicPlayer::GetInstance();
		if (adaptiveMusic.IsPlaying()) adaptiveMusic.Pause(false);
		else Mix_ResumeMusic();
	}
}

int AudioSystem::GetSoundPlayRequestCount(const std::string& soundKey)
{
	const auto it = gSoundPlayRequestCounts.find(soundKey);
	return it == gSoundPlayRequestCounts.end() ? 0 : it->second;
}

void AudioSystem::PlayLoopingSound(const std::string& soundKey, float volume)
{
	if (!IsAudioAvailable()) return;

	Mix_Chunk* sound = ResourceManager::GetInstance().GetSound(soundKey);
	if (!sound) return;

	volume = std::clamp(volume, 0.0f, 1.0f);
	const int finalVolume = static_cast<int>(
		MIX_MAX_VOLUME * masterVolume * soundVolume * volume);

	auto existing = loopingSounds.find(soundKey);
	if (existing != loopingSounds.end()) {
		if (ChannelOwnsChunk(existing->second.channel, existing->second.chunk)) {
			existing->second.volume = volume;
			Mix_Volume(existing->second.channel, finalVolume);
			return;
		}
		// 声道可能已停止或被 SDL_mixer 复用；绝不能误停新资源，但要清除旧雨声音量。
		ResetReleasedLoopChannelVolume(existing->second.channel, existing->second.chunk);
		loopingSounds.erase(existing);
	}

	// SDL_mixer 用 loops=-1 表示无限循环；保存实际分配的声道，结束天气时只停雨声，
	// 不会误伤同一时刻的植物、僵尸和 UI 音效。
	const int channel = Mix_PlayChannel(-1, sound, -1);
	if (channel >= 0) {
		Mix_Volume(channel, finalVolume);
		loopingSounds[soundKey] = { channel, volume, sound };
	}
}

void AudioSystem::StopLoopingSound(const std::string& soundKey)
{
	auto it = loopingSounds.find(soundKey);
	if (it == loopingSounds.end()) return;
	if (IsAudioAvailable()) {
		// 只有声道仍播放本循环资源时才停止；编号被复用后不可误伤普通音效。
		if (ChannelOwnsChunk(it->second.channel, it->second.chunk)) {
			Mix_HaltChannel(it->second.channel);
		}
		ResetReleasedLoopChannelVolume(it->second.channel, it->second.chunk);
	}
	loopingSounds.erase(it);
}

bool AudioSystem::IsLoopingSoundPlaying(const std::string& soundKey)
{
	auto it = loopingSounds.find(soundKey);
	return IsAudioAvailable() && it != loopingSounds.end()
		&& ChannelOwnsChunk(it->second.channel, it->second.chunk);
}

void AudioSystem::UpdateAdaptiveMusic(float deltaTime, int hostileZombieCount)
{
	AdaptiveMusicPlayer::GetInstance().Update(deltaTime, hostileZombieCount);
}

void AudioSystem::StartMusicBurst()
{
	AdaptiveMusicPlayer::GetInstance().StartBurst();
}

bool AudioSystem::IsAdaptiveMusicPlaying()
{
	return AdaptiveMusicPlayer::GetInstance().IsPlaying();
}

int AudioSystem::GetAdaptiveMusicCurrentTune()
{
	return static_cast<int>(AdaptiveMusicPlayer::GetInstance().GetCurrentTune());
}

int AudioSystem::GetAdaptiveMusicPreparedTune()
{
	return static_cast<int>(AdaptiveMusicPlayer::GetInstance().GetPreparedTune());
}

bool AudioSystem::DidAdaptiveMusicLastPlayStartImmediately()
{
	return AdaptiveMusicPlayer::GetInstance().DidLastPlayStartImmediately();
}

int AudioSystem::GetAdaptiveMusicLastPreparationMilliseconds()
{
	return AdaptiveMusicPlayer::GetInstance().GetLastPreparationMilliseconds();
}

int AudioSystem::GetAdaptiveMusicLastPlayHandoffMicroseconds()
{
	return AdaptiveMusicPlayer::GetInstance().GetLastPlayHandoffMicroseconds();
}

void AudioSystem::UpdateVolume()
{
	if (!IsAudioAvailable()) return;

	// 更新音乐音量
	int musicVol = static_cast<int>(MIX_MAX_VOLUME * masterVolume * musicVolume * musicSceneGain);
	Mix_VolumeMusic(musicVol);
	AdaptiveMusicPlayer::GetInstance().SetVolume(masterVolume * musicVolume * musicSceneGain);

	// 循环环境音会跨越设置面板中的音量调整，需按各自请求音量同步声道；
	// 一次性音效播放完即回收，不在这里追踪。
	for (auto it = loopingSounds.begin(); it != loopingSounds.end();) {
		if (!ChannelOwnsChunk(it->second.channel, it->second.chunk)) {
			ResetReleasedLoopChannelVolume(it->second.channel, it->second.chunk);
			it = loopingSounds.erase(it);
			continue;
		}
		const int loopVolume = static_cast<int>(MIX_MAX_VOLUME * masterVolume * soundVolume
			* it->second.volume);
		Mix_Volume(it->second.channel, loopVolume);
		++it;
	}
}

bool AudioSystem::IsAudioAvailable()
{
	return Mix_QuerySpec(nullptr, nullptr, nullptr) != 0;
}
