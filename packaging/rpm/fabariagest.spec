# Pacchetto per Fedora, Mageia e openSUSE. La versione si passa con
# rpmbuild --define "versione 3.0.1"
%{!?versione: %global versione 3.0}
%global debug_package %{nil}
# Le librerie del programma stanno nella sua cartella e non si offrono ad altri
%global __provides_exclude_from ^/opt/FabariaGest/.*$
%global __requires_exclude ^lib.*_fabaria.*$

Name:           fabariagest
Version:        %{versione}
Release:        1%{?dist}
Summary:        Software per la gestione di aziende
License:        LGPL-3.0-only AND MIT AND LGPL-2.1-or-later
Group:          Office
URL:            https://github.com/kratos83/FabariaGest
Source0:        fabariagest-%{version}.tar.gz

BuildRequires:  cmake
BuildRequires:  gcc-c++
BuildRequires:  make
BuildRequires:  pkgconfig(libcrypto)
BuildRequires:  cmake(Qt5Concurrent)
BuildRequires:  cmake(Qt5Core)
BuildRequires:  cmake(Qt5Gui)
BuildRequires:  cmake(Qt5Network)
BuildRequires:  cmake(Qt5LinguistTools)
BuildRequires:  cmake(Qt5PrintSupport)
BuildRequires:  cmake(Qt5Qml)
BuildRequires:  cmake(Qt5Quick)
BuildRequires:  cmake(Qt5QuickWidgets)
BuildRequires:  cmake(Qt5Sql)
BuildRequires:  cmake(Qt5Svg)
BuildRequires:  cmake(Qt5Widgets)
BuildRequires:  cmake(Qt5Xml)

# Il driver del database, i moduli QML, gli strumenti per le copie di sicurezza
%if 0%{?suse_version}
BuildRequires:  libQt5Gui-private-headers-devel
Requires:       libQt5Sql5-mysql
Requires:       libQtQuick5
Requires:       mariadb-client
Recommends:     mariadb
%endif
%if 0%{?fedora}
BuildRequires:  qt5-qtbase-private-devel
Requires:       qt5-qtbase-mysql%{?_isa}
Requires:       qt5-qtdeclarative%{?_isa}
Requires:       mariadb
Recommends:     mariadb-server
%endif
%if 0%{?mageia}
Requires:       %{_lib}qt5-database-plugin-mysql
Requires:       qtdeclarative5
Requires:       mariadb-client
Recommends:     mariadb
%endif
Requires:       unzip

%description
FabariaGest aiuta a organizzare le attività commerciali di un'azienda:
fatture, anche elettroniche, preventivi, ordini, magazzino, clienti e
articoli, con i dati in un database MariaDB.
Il server MariaDB serve soltanto sul computer che conserva i dati.

%prep
%setup -q

%build
cmake -S . -B costruzione -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=%{_prefix} \
      -DFABARIAGEST_VERSION=%{version} -DCMAKE_C_FLAGS="%{optflags}" -DCMAKE_CXX_FLAGS="%{optflags}"
cmake --build costruzione %{?_smp_mflags}

%install
DESTDIR=%{buildroot} cmake --install costruzione

%files
%license LICENSE LICENSE-qrcodegen.txt
%doc README.md
/opt/FabariaGest
%{_bindir}/fabaria
%{_datadir}/applications/fabaria.desktop
%{_datadir}/applications/fabaria-backup.desktop
