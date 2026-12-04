include(BuildVeyonPlugin)

build_veyon_plugin(macos-platform
	NAME MacOSPlatform
	SOURCES
	MacOSPlatformPlugin.cpp
	MacOSPlatformPlugin.h
	MacOSCoreFunctions.cpp
	MacOSCoreFunctions.h
	MacOSFilesystemFunctions.cpp
	MacOSFilesystemFunctions.h
	MacOSInputDeviceFunctions.cpp
	MacOSInputDeviceFunctions.h
	MacOSKeyboardLayout.cpp
	MacOSKeyboardLayout.h
	MacOSNetworkFunctions.cpp
	MacOSNetworkFunctions.h
	MacOSServiceFunctions.cpp
	MacOSServiceFunctions.h
	MacOSSessionFunctions.cpp
	MacOSSessionFunctions.h
	MacOSUserFunctions.cpp
	MacOSUserFunctions.h
)

# Carbon headers must not be mixed with other sources (macro clashes)
set_source_files_properties(MacOSKeyboardLayout.cpp PROPERTIES SKIP_UNITY_BUILD_INCLUSION TRUE)

target_link_libraries(macos-platform PRIVATE Qt${QT_MAJOR_VERSION}::Network "-framework Carbon")
