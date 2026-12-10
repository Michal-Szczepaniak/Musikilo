#include "audioplayer.h"

bool AudioPlayer::hasSource() const
{
    return !source().isEmpty();
}

void AudioPlayer::pause()
{
    _player.pause();
}

void AudioPlayer::stop()
{
    _player.stop();
}

qint64 AudioPlayer::duration() const
{
    return _player.duration();
}

qint64 AudioPlayer::position() const
{
    return _player.position();
}

void AudioPlayer::setPosition(qint64 position)
{
    _player.setPosition(position);
}
