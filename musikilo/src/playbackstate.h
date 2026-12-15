#ifndef PLAYBACKSTATE_H
#define PLAYBACKSTATE_H

#include <QMediaPlayer>

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
using PlaybackState = QMediaPlayer::PlaybackState;
#else
using PlaybackState = QMediaPlayer::State;
#endif

#endif // PLAYBACKSTATE_H
