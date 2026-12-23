# Musikilo D-Bus API

Musikilo implements the standard [MPRIS 2](https://specifications.freedesktop.org/mpris-spec/latest/) interfaces, plus one Musikilo-specific interface, `com.verdanditeam.Musikilo`. That interface adds sources, browsing and plugin features.

| | |
|---|---|
| Bus | session |
| Service | `org.mpris.MediaPlayer2.musikilo` |
| Object | `/org/mpris/MediaPlayer2` |

The object exposes these interfaces:

- `org.mpris.MediaPlayer2`
- `org.mpris.MediaPlayer2.Player`
- `org.mpris.MediaPlayer2.TrackList`
- `com.verdanditeam.Musikilo`

The service only exists while Musikilo is running. It isn't D-Bus activatable, so Musikilo has to be started first.

## Concepts

### Sources

A *source* is one plugin that the user configured in Musikilo, for example a Nextcloud server or a Qobuz account. Each source has a user-chosen **name** and a **type**:

| Type | |
|---|---|
| `file` | Local files |
| `http` | Internet radio |
| `nextcloud` | Nextcloud / WebDAV |
| `subsonic` | Subsonic |
| `qobuz` | Qobuz |
| `mpd` | MPD (remote control) |
| `kodi` | Kodi (remote control) |
| `squeezebox` | SqueezeBox (remote control) |
| `tauon` | Tauon (remote control) |

Only one source is active at a time. Browsing, the play queue, playback and plugin controls all refer to the current source.

### Paths

A *path* points at something in the current source: a folder, album, playlist or track. Paths are opaque strings, and their format depends on the source type. Don't build them yourself. Take them from `FolderListed` entries or from the `musikilo:path` track metadata key. `/` is the root folder of every source.

## `com.verdanditeam.Musikilo`

### Properties

All properties send `org.freedesktop.DBus.Properties.PropertiesChanged` when they change.

| Property | Type | Access | Description |
|---|---|---|---|
| `Sources` | `a{sv}` | read | Configured sources: name → type (string). |
| `CurrentSource` | `s` | read/write | Name of the active source. Writing it switches sources. An unknown name is ignored. |
| `Searchable` | `b` | read | Whether the current source supports `Search`. |
| `Consume` | `b` | read/write | Consume mode: each track is removed from the queue once it has played. |
| `Bitrate` | `s` | read | Bitrate of the playing track in kbps, as a string. It may be empty, depending on the source. |
| `PluginControls` | `a{sv}` | read | The current source's controls. See [Plugin controls](#plugin-controls). |

### Methods

#### `ListFolder(s path)`

Opens the folder at `path` in the current source. Pass `/` for the root. The result arrives later in `FolderListed`.

#### `Search(s query)`

Searches the current source. The results arrive in `FolderListed`, in the same format as a folder. Nothing happens if `Searchable` is false or the query is blank.

#### `PlayPath(s path)`

Clears the play queue, then adds everything at `path` (a single track, or all tracks of an album, playlist or folder) and plays the first track.

To add to the end of the queue without clearing it, use `org.mpris.MediaPlayer2.TrackList.AddTrack` with the same path.

#### `SetPluginControl(s key, v value)`

Sets a single key of `PluginControls`. All other keys keep their current values. For example, `SetPluginControl("favorite_track", <true>)` adds the playing track to the user's favorites in sources that support it.

### Signals

#### `FolderListed(aa{sv} entries)`

Sent when a folder listing or a search result is ready. Each entry has:

| Key | Type | Description |
|---|---|---|
| `name` | `s` | Display name |
| `path` | `s` | Path to pass to `ListFolder`, `PlayPath` or `AddTrack` |
| `isDir` | `b` | `true` for folders (open with `ListFolder`), `false` for tracks |

Most sources put a `..` entry first that points to the parent folder.

The signal doesn't say which request it answers. Match it to the last `ListFolder` or `Search` you called. It is also sent when the user browses in Musikilo itself, because the app and the API share one file browser. Calling `ListFolder` or `Search` moves Musikilo's own browser too.

#### `ErrorOccurred(s message)`

A user-readable error from the player, the play queue or the file browser. Examples: a login failure, a track that can't be streamed, or a network error.

## Plugin controls

`PluginControls` holds the extra features of the current source. The keys depend on the source type, and it is empty for sources without extra features. Read it to show state, and change keys with `SetPluginControl`. Keys that trigger an action, such as `create_playlist`, are reset after the source handles them.

For example, a `qobuz` source provides:

| Key | Type | Description |
|---|---|---|
| `has_track`, `has_album`, `has_artist` | `b` | Whether the playing track has a track, album or artist that can be favorited |
| `favorite_track`, `favorite_album`, `favorite_artist` | `b` | Favorite state. Set it to add or remove the favorite |
| `playlists` | `as` | Names of the user's own playlists |
| `playlist_ids` | `as` | Their IDs, in the same order |
| `add_to_playlist` | `i` | Set to an index into `playlists` to add the playing track to that playlist |
| `remove_from_playlist` | `i` | Set to an index to remove the playing track from that playlist |
| `create_playlist` | `s` | Set to a name to create a playlist |
| `delete_playlist` | `s` | Set to a playlist ID to delete it |
| `status` | `s` | Result of the last action, e.g. "Added to Road trip" |

Remote-control sources (`mpd`, `kodi`, `squeezebox`, `tauon`) expose their own player settings here in the same way.

## Additions to the standard MPRIS interfaces

The standard interfaces follow the MPRIS 2 spec. These parts behave in a Musikilo-specific way.

### `org.mpris.MediaPlayer2.Player`

- `LoopStatus`: `Track` repeats the current track, `Playlist` repeats the whole queue, and `None` turns both off.
- `Shuffle` is read/write.
- `Volume` is always `1.0` and can't be changed.
- `OpenUri` does nothing. Use `PlayPath` instead.

### `org.mpris.MediaPlayer2.TrackList`

This interface is the play queue of the current source.

- Track IDs look like `/com/verdanditeam/musikilo/track/<n>`. They stay valid until the track leaves the queue, and are never reused. When the source changes or the queue is cleared, `TrackListReplaced` is sent with new IDs.
- `AddTrack(uri, afterTrack, setAsCurrent)`: `uri` is a Musikilo **path**, not a URI. A path can add many tracks if it points to an album, playlist or folder. Tracks are always added to the end of the queue, so `afterTrack` is ignored. With `setAsCurrent`, playback jumps to the first added track. Tracks are added later, once the source has fetched them, and each one is announced with `TrackAdded`.
- Track metadata includes the extra key `musikilo:path` (`s`). For tracks other than the playing one, metadata contains only `mpris:trackid`, `xesam:title` and `musikilo:path`.

## Examples

These examples use `gdbus`. `busctl --user` and `qdbus` work just as well.

```sh
# Shorthands
DEST="--session --dest org.mpris.MediaPlayer2.musikilo --object-path /org/mpris/MediaPlayer2"
IFACE=com.verdanditeam.Musikilo

# List sources and switch to one
gdbus call $DEST --method org.freedesktop.DBus.Properties.Get $IFACE Sources
gdbus call $DEST --method org.freedesktop.DBus.Properties.Set $IFACE CurrentSource "<'My Qobuz'>"

# Watch for listings and errors (in a second terminal)
gdbus monitor --session --dest org.mpris.MediaPlayer2.musikilo

# Browse the root folder, then a path taken from FolderListed
gdbus call $DEST --method $IFACE.ListFolder "/"
gdbus call $DEST --method $IFACE.ListFolder "favorites/albums"

# Search, play an album, queue a track
gdbus call $DEST --method $IFACE.Search "nils frahm"
gdbus call $DEST --method $IFACE.PlayPath "album/0886445612345"
gdbus call $DEST --method org.mpris.MediaPlayer2.TrackList.AddTrack \
    "track/12345" "/org/mpris/MediaPlayer2/TrackList/NoTrack" false

# Favorite the playing track
gdbus call $DEST --method $IFACE.SetPluginControl favorite_track "<true>"

# Standard MPRIS
gdbus call $DEST --method org.mpris.MediaPlayer2.Player.PlayPause
gdbus call $DEST --method org.freedesktop.DBus.Properties.Set \
    org.mpris.MediaPlayer2.Player LoopStatus "<'Playlist'>"
```

## Sailfish OS

Musikilo installs a Sailjail permission, `/etc/sailjail/permissions/Musikilo.permission`. It lets a sandboxed app call Musikilo's service and receive its signals. To use it, add `Musikilo` to the `Permissions` line in the client's `.desktop` file:

```ini
[X-Sailjail]
Permissions=Musikilo
OrganizationName=org.example
ApplicationName=myapp
```

Sailjail asks the user to allow the permission when the client is first launched. Clients that aren't sandboxed don't need it.

Musikilo can run sandboxed too: the `Audio` permission lets it own its `org.mpris.MediaPlayer2.*` name.
