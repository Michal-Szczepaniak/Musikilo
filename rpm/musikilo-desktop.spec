Name:           musikilo
Version:        2.6.2
Release:        0
Summary:        Music player for local files, radio, Nextcloud, Qobuz, MPD, Kodi, Subsonic and SqueezeBox
License:        GPL-3.0-or-later
URL:            https://github.com/Michal-Szczepaniak/Musikilo
Source0:        %{name}-%{version}.tar.bz2
BuildRequires:  gcc-c++
BuildRequires:  hicolor-icon-theme
BuildRequires:  qt6-base-common-devel
BuildRequires:  cmake(Qt6Core)
BuildRequires:  cmake(Qt6DBus)
BuildRequires:  cmake(Qt6Gui)
BuildRequires:  cmake(Qt6LinguistTools)
BuildRequires:  cmake(Qt6Multimedia)
BuildRequires:  cmake(Qt6Network)
BuildRequires:  cmake(Qt6Qml)
BuildRequires:  cmake(Qt6Quick)
BuildRequires:  cmake(Qt6QuickControls2)
BuildRequires:  cmake(Qt6Widgets)
BuildRequires:  cmake(Qt6Xml)
Requires:       qt6-declarative-imports
Requires:       qt6-multimedia-imports
Requires:       qt6-network-tls
Recommends:     kf6-qqc2-desktop-style
Suggests:       squeezelite

%description
Musikilo plays music from local files, internet radio, Nextcloud (WebDAV), Qobuz
and Subsonic, and remote controls MPD, Kodi, SqueezeBox and Tauon.

%prep
%autosetup

%build
qmake6 VERSION=%{version} PREFIX=%{_prefix} \
    QMAKE_CXXFLAGS+="%{optflags}" QMAKE_LFLAGS+="%{?build_ldflags}"
%make_build

%install
make INSTALL_ROOT=%{buildroot} install

%files
%license COPYING
%{_bindir}/%{name}
%{_datadir}/applications/%{name}.desktop
%{_datadir}/icons/hicolor/128x128/apps/%{name}.png

%changelog
