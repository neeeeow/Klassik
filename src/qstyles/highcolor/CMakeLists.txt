add_library(highcolor-style MODULE
  highcolor.cpp
)

set_target_properties(highcolor-style PROPERTIES
  OUTPUT_NAME com.github.neeeeow.klassik.qstyles.highcolor
)

target_link_libraries(highcolor-style PRIVATE
  Qt::Widgets
  Qt::WidgetsPrivate
)

install(TARGETS highcolor-style DESTINATION ${KDE_INSTALL_QTPLUGINDIR}/styles/)
