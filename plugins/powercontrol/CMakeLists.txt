include(BuildVeyonPlugin)

build_veyon_plugin(powercontrol
	NAME PowerControl
	SOURCES
	PowerControlConfiguration.h
	PowerControlConfigurationPage.cpp
	PowerControlConfigurationPage.h
	PowerControlFeaturePlugin.cpp
	PowerControlFeaturePlugin.h
	PowerDownTimeInputDialog.cpp
	PowerDownTimeInputDialog.h
	PowerDownTimeInputDialog.ui
	powercontrol.qrc
	)

# own translations of the Wake-on-LAN relay configuration (powercontrol_<locale>.qm next to
# Veyon's translations, loaded by the plugin) - Veyon's own translations stay untouched
include(CreateTranslations)
file(GLOB powercontrol_translations ${CMAKE_CURRENT_SOURCE_DIR}/powercontrol_*.ts)
set(powercontrol_translation_sources
	${CMAKE_CURRENT_SOURCE_DIR}/PowerControlConfigurationPage.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/PowerControlConfigurationPage.h)
create_translations(powercontrol "${powercontrol_translations}" "${powercontrol_translation_sources}")
