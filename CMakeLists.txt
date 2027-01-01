cmake_minimum_required(VERSION 3.15)

project(TruckerToolbox LANGUAGES CXX)

if(NOT MSVC)
    message(FATAL_ERROR "TruckerToolbox must be built with the MSVC compiler.")
endif()

# The version is maintained in version.txt. Changing it triggers a new configure step.
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/version.txt")
file(STRINGS version.txt TRUCKERTOOLBOX_VERSION LIMIT_COUNT 1)
string(STRIP "${TRUCKERTOOLBOX_VERSION}" TRUCKERTOOLBOX_VERSION)
if(NOT TRUCKERTOOLBOX_VERSION MATCHES "^[0-9A-Za-z.+_-]+$")
    message(FATAL_ERROR "version.txt must contain a version such as 1.0.0 or 1.1.0-beta.")
endif()

# The details shown in the settings are maintained in info.txt, one "Key=Value" per line.
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/info.txt")
file(READ info.txt INFO_TEXT)
foreach(key GameVersion Author Testers Website)
    if(NOT "\n${INFO_TEXT}" MATCHES "[^0-9A-Za-z]${key}[ \t]*=([^\r\n]*)")
        message(FATAL_ERROR "info.txt must contain a line that starts with ${key}=.")
    endif()
    string(STRIP "${CMAKE_MATCH_1}" INFO_${key})
endforeach()
# The link in the settings opens this address.
if(NOT INFO_Website MATCHES "^https://[^ \t]+$")
    message(FATAL_ERROR "info.txt must contain Website with an address that starts with https://.")
endif()
configure_file(src/menu/info.h.in "${CMAKE_CURRENT_BINARY_DIR}/generated/info.h" @ONLY)

# The default settings are maintained in defaults.txt, with the same entries as in
# TruckerToolbox.ini. Prices and times are passed on as whole numbers, for example 180
# for 1.80.
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/defaults.txt")
file(READ defaults.txt DEFAULTS_TEXT)
foreach(key PricePerLiter PricePerKWh SecondsPerLiter SecondsPerKWh)
    if(key MATCHES "^Price")
        set(decimals "[0-9][0-9]")
        set(example "1.80")
    else()
        set(decimals "[0-9]")
        set(example "0.5")
    endif()
    if(NOT "\n${DEFAULTS_TEXT}\n" MATCHES "[\r\n]${key}[ \t]*=[ \t]*([0-9]+)[.,](${decimals})[ \t]*[\r\n]")
        message(FATAL_ERROR "defaults.txt must contain ${key} with a value such as ${example}.")
    endif()
    string(REGEX REPLACE "^0+([0-9])" "\\1" DEFAULT_${key} "${CMAKE_MATCH_1}${CMAKE_MATCH_2}")
endforeach()

if(NOT "\n${DEFAULTS_TEXT}\n" MATCHES "[\r\n]TimeLapseSeconds[ \t]*=[ \t]*([1-9][0-9]?[0-9]?)[ \t]*[\r\n]")
    message(FATAL_ERROR "defaults.txt must contain TimeLapseSeconds with a whole number such as 3.")
endif()
set(DEFAULT_TimeLapseSeconds "${CMAKE_MATCH_1}")

# Sets DEFAULT_<key> to the value that belongs to the text in the file. The remaining
# arguments are pairs of a text and its value.
function(read_default_choice key)
    set(texts "")
    set(choices ${ARGN})
    while(choices)
        list(POP_FRONT choices text value)
        list(APPEND texts "${text}")
        if("\n${DEFAULTS_TEXT}\n" MATCHES "[\r\n]${key}[ \t]*=[ \t]*([^\r\n]*)[\r\n]")
            string(STRIP "${CMAKE_MATCH_1}" found)
            if(found STREQUAL text)
                set(DEFAULT_${key} "${value}" PARENT_SCOPE)
                return()
            endif()
        endif()
    endwhile()
    list(JOIN texts " or " texts)
    message(FATAL_ERROR "defaults.txt must contain ${key} with the value ${texts}.")
endfunction()
read_default_choice(Language en settings::language::english de settings::language::german
    fr settings::language::french pl settings::language::polish tr settings::language::turkish
    pt-br settings::language::portuguese es settings::language::spanish it settings::language::italian
    cs settings::language::czech)
read_default_choice(UsePrice off false on true)
read_default_choice(UseTime off false on true)
read_default_choice(SleepWithTime off false on true)
read_default_choice(TankMode fill false fill+drain true)
read_default_choice(TuningLimits free false realistic true)
read_default_choice(TrailerGrip off false on true)
read_default_choice(TrailerHeight off false on true)
read_default_choice(BusLowering off false on true)
read_default_choice(ReversingCameraTruck off false on true)
read_default_choice(ReversingCameraTrailer off false on true)
read_default_choice(TreeDistance default 1 2x 2 4x 4)
read_default_choice(GrassDistance default 1 2x 2 4x 4)
read_default_choice(MirrorFov default false realistic true)
read_default_choice(MirrorWidgetPosition default false corners true)
read_default_choice(NavigationFov default false improved true)
read_default_choice(NavigationColors default settings::map_preset::game maps settings::map_preset::maps
    custom settings::map_preset::custom)
read_default_choice(RoadBarriers default false dots true)
read_default_choice(MapMode default false overlay true)
read_default_choice(RoadBlocks default false open true)
read_default_choice(TollGates default false open true)
read_default_choice(DrunkPassengers off settings::drunk_level::off medium settings::drunk_level::medium
    strong settings::drunk_level::strong)
read_default_choice(Widget off settings::widget_visibility::off on settings::widget_visibility::on
    inside settings::widget_visibility::inside outside settings::widget_visibility::outside)
read_default_choice(WidgetBackgroundStyle default false continuous true)
read_default_choice(WidgetPosition top_left settings::widget_place::top_left top settings::widget_place::top
    top_right settings::widget_place::top_right bottom_left settings::widget_place::bottom_left
    bottom settings::widget_place::bottom bottom_right settings::widget_place::bottom_right)
read_default_choice(NaviWidget off settings::widget_visibility::off on settings::widget_visibility::on
    inside settings::widget_visibility::inside outside settings::widget_visibility::outside)
read_default_choice(NaviWidgetPosition top_left settings::widget_place::top_left top settings::widget_place::top
    top_right settings::widget_place::top_right bottom_left settings::widget_place::bottom_left
    bottom settings::widget_place::bottom bottom_right settings::widget_place::bottom_right)
read_default_choice(NaviWidgetFov default false improved true)
read_default_choice(NaviWidgetFormat landscape settings::navi_format::landscape portrait settings::navi_format::portrait
    square settings::navi_format::square)
read_default_choice(NaviWidgetLength short settings::navi_length::shorter default settings::navi_length::standard
    long settings::navi_length::longer)
read_default_choice(NoDamage off false on true)
read_default_choice(NoWear off false on true)
read_default_choice(HeadlightRange default 10 1.5x 15 2x 20 3x 30)
read_default_choice(HeadlightBrightness default 10 1.5x 15 2x 20 3x 30)
read_default_choice(HeadlightColor default settings::light_color::standard halogen settings::light_color::halogen
    xenon settings::light_color::xenon led settings::light_color::led)
read_default_choice(HeadlightAngle default settings::light_angle::standard wide settings::light_angle::wide
    extra-wide settings::light_angle::extra_wide)
read_default_choice(HeadlightLeveling off false on true)
read_default_choice(DaytimeLightBrightness default settings::daytime_brightness::standard
    off settings::daytime_brightness::off dimmed settings::daytime_brightness::dimmed
    full settings::daytime_brightness::full)
read_default_choice(AmbientLightBrightness default settings::ambient_brightness::standard
    off settings::ambient_brightness::off dimmed settings::ambient_brightness::dimmed
    bright settings::ambient_brightness::bright)
read_default_choice(MatrixHighBeam off false on true)
read_default_choice(MatrixHighBeamOnlyLed off false on true)
read_default_choice(MatrixHighBeamBrightness default 10 1.5x 15 2x 20 3x 30)
read_default_choice(CorneringLights off false on true)
read_default_choice(CorneringLightIndicators off false on true)
read_default_choice(CorneringLightReverse off false on true)
read_default_choice(TimeLapseSpeed off settings::time_lapse_speed::off slow settings::time_lapse_speed::slow
    medium settings::time_lapse_speed::medium fast settings::time_lapse_speed::fast)

# The zoom is the text default, which is stored as 0, or a distance from 100 to 10000.
if("\n${DEFAULTS_TEXT}\n" MATCHES "[\r\n]NavigationZoom[ \t]*=[ \t]*default[ \t]*[\r\n]")
    set(DEFAULT_NavigationZoom 0)
elseif("\n${DEFAULTS_TEXT}\n" MATCHES "[\r\n]NavigationZoom[ \t]*=[ \t]*([1-9][0-9][0-9][0-9]?|10000)[ \t]*[\r\n]")
    set(DEFAULT_NavigationZoom "${CMAKE_MATCH_1}")
else()
    message(FATAL_ERROR "defaults.txt must contain NavigationZoom with the value default or a distance from 100 to 10000.")
endif()

# The size of the mirror widgets is the text default, or 25% to 150% in steps of 5.
if("\n${DEFAULTS_TEXT}\n" MATCHES "[\r\n]MirrorWidgetSize[ \t]*=[ \t]*default[ \t]*[\r\n]")
    set(DEFAULT_MirrorWidgetSize 100)
elseif("\n${DEFAULTS_TEXT}\n" MATCHES
        "[\r\n]MirrorWidgetSize[ \t]*=[ \t]*(25|[3-9][05]|1[0-4][05]|150)%[ \t]*[\r\n]")
    set(DEFAULT_MirrorWidgetSize "${CMAKE_MATCH_1}")
else()
    message(FATAL_ERROR "defaults.txt must contain MirrorWidgetSize with the value default or a size from 25% to 150% in steps of 5.")
endif()

# The background of the widget is 0% to 100% in steps of 5.
if(NOT "\n${DEFAULTS_TEXT}\n" MATCHES "[\r\n]WidgetBackground[ \t]*=[ \t]*([05]|[1-9][05]|100)%[ \t]*[\r\n]")
    message(FATAL_ERROR "defaults.txt must contain WidgetBackground with a value from 0% to 100% in steps of 5.")
endif()
set(DEFAULT_WidgetBackground "${CMAKE_MATCH_1}")

# The brightness of the texts and symbols of the widget is 20% to 100% in steps of 5.
if(NOT "\n${DEFAULTS_TEXT}\n" MATCHES "[\r\n]WidgetBrightness[ \t]*=[ \t]*([2-9][05]|100)%[ \t]*[\r\n]")
    message(FATAL_ERROR "defaults.txt must contain WidgetBrightness with a value from 20% to 100% in steps of 5.")
endif()
set(DEFAULT_WidgetBrightness "${CMAKE_MATCH_1}")

# The size of the widgets and of the navi widget is 50% to 200% in steps of 5.
if(NOT "\n${DEFAULTS_TEXT}\n" MATCHES "[\r\n]WidgetSize[ \t]*=[ \t]*([5-9][05]|1[0-9][05]|200)%[ \t]*[\r\n]")
    message(FATAL_ERROR "defaults.txt must contain WidgetSize with a value from 50% to 200% in steps of 5.")
endif()
set(DEFAULT_WidgetSize "${CMAKE_MATCH_1}")
if(NOT "\n${DEFAULTS_TEXT}\n" MATCHES "[\r\n]NaviWidgetSize[ \t]*=[ \t]*([5-9][05]|1[0-9][05]|200)%[ \t]*[\r\n]")
    message(FATAL_ERROR "defaults.txt must contain NaviWidgetSize with a value from 50% to 200% in steps of 5.")
endif()
set(DEFAULT_NaviWidgetSize "${CMAKE_MATCH_1}")
if(NOT "\n${DEFAULTS_TEXT}\n" MATCHES "[\r\n]NaviWidgetBackground[ \t]*=[ \t]*([05]|[1-9][05]|100)%[ \t]*[\r\n]")
    message(FATAL_ERROR "defaults.txt must contain NaviWidgetBackground with a value from 0% to 100% in steps of 5.")
endif()
set(DEFAULT_NaviWidgetBackground "${CMAKE_MATCH_1}")

# The cornering lights have a brightness from 10% to 200% and a width from 40 to 120 degrees, both in steps of 5.
if(NOT "\n${DEFAULTS_TEXT}\n" MATCHES "[\r\n]CorneringLightBrightness[ \t]*=[ \t]*([1-9][05]|1[0-9][05]|200)%[ \t]*[\r\n]")
    message(FATAL_ERROR "defaults.txt must contain CorneringLightBrightness with a value from 10% to 200% in steps of 5.")
endif()
set(DEFAULT_CorneringLightBrightness "${CMAKE_MATCH_1}")
if(NOT "\n${DEFAULTS_TEXT}\n" MATCHES "[\r\n]CorneringLightWidth[ \t]*=[ \t]*([4-9][05]|1[01][05]|120)[ \t]*[\r\n]")
    message(FATAL_ERROR "defaults.txt must contain CorneringLightWidth with a value from 40 to 120 in steps of 5.")
endif()
set(DEFAULT_CorneringLightWidth "${CMAKE_MATCH_1}")

# The cornering lights are on from 5% to 90% of the full steering in steps of 5, and up to 20 to 100 km/h in steps of 5.
# They are always on below 1 to 20 km/h. 0 switches both functions off.
if(NOT "\n${DEFAULTS_TEXT}\n" MATCHES "[\r\n]CorneringLightThreshold[ \t]*=[ \t]*([05]|[1-8][05]|90)%[ \t]*[\r\n]")
    message(FATAL_ERROR "defaults.txt must contain CorneringLightThreshold with a value from 0% to 90% in steps of 5.")
endif()
set(DEFAULT_CorneringLightThreshold "${CMAKE_MATCH_1}")
if(NOT "\n${DEFAULTS_TEXT}\n" MATCHES "[\r\n]CorneringLightAlwaysOnSpeed[ \t]*=[ \t]*([0-9]|1[0-9]|20)[ \t]*[\r\n]")
    message(FATAL_ERROR "defaults.txt must contain CorneringLightAlwaysOnSpeed with a value from 0 to 20.")
endif()
set(DEFAULT_CorneringLightAlwaysOnSpeed "${CMAKE_MATCH_1}")
if(NOT "\n${DEFAULTS_TEXT}\n" MATCHES "[\r\n]CorneringLightMaxSpeed[ \t]*=[ \t]*([2-9][05]|100)[ \t]*[\r\n]")
    message(FATAL_ERROR "defaults.txt must contain CorneringLightMaxSpeed with a value from 20 to 100 in steps of 5.")
endif()
set(DEFAULT_CorneringLightMaxSpeed "${CMAKE_MATCH_1}")

# The entries of the widget in their order, separated by commas. The names are the ones of settings::widget_item.
if(NOT "\n${DEFAULTS_TEXT}\n" MATCHES "[\r\n]WidgetItems[ \t]*=[ \t]*([a-z_,]+)[ \t]*[\r\n]")
    message(FATAL_ERROR "defaults.txt must contain WidgetItems with a value such as time,speed,fuel.")
endif()
string(REPLACE "," ";" widget_items "${CMAKE_MATCH_1}")
set(DEFAULT_WidgetItemCount 0)
set(DEFAULT_WidgetItems "")
foreach(item ${widget_items})
    if(NOT item MATCHES "^(time|real_time|rest|break|speed|speed_limit|gear|engine_brake|cruise_control|fuel|blinkers|lights|lamps|destination|distance|driving_time|arrival|remaining_time|cargo|income|satisfaction|damage|money)$")
        message(FATAL_ERROR "WidgetItems in defaults.txt contains the unknown entry ${item}.")
    endif()
    string(REGEX REPLACE "^break$" "mandatory_break" item "${item}")
    if(DEFAULT_WidgetItemCount GREATER 0)
        string(APPEND DEFAULT_WidgetItems ", ")
    endif()
    string(APPEND DEFAULT_WidgetItems "settings::widget_item::${item}")
    math(EXPR DEFAULT_WidgetItemCount "${DEFAULT_WidgetItemCount} + 1")
endforeach()

# The factors for the money and the experience points are the text default, or 0x to 50x. Below 1x the steps are 0.1, above it 0.5.
foreach(key TruckPayout BusPayout TruckXP BusXP)
    if("\n${DEFAULTS_TEXT}\n" MATCHES "[\r\n]${key}[ \t]*=[ \t]*default[ \t]*[\r\n]")
        set(DEFAULT_${key} 10)
    elseif("\n${DEFAULTS_TEXT}\n" MATCHES "[\r\n]${key}[ \t]*=[ \t]*0[.]([1-9])x[ \t]*[\r\n]")
        set(DEFAULT_${key} "${CMAKE_MATCH_1}")
    elseif("\n${DEFAULTS_TEXT}\n" MATCHES "[\r\n]${key}[ \t]*=[ \t]*0x[ \t]*[\r\n]")
        set(DEFAULT_${key} 0)
    elseif("\n${DEFAULTS_TEXT}\n" MATCHES "[\r\n]${key}[ \t]*=[ \t]*([1-9]|[1-4][0-9])[.]5x[ \t]*[\r\n]")
        set(DEFAULT_${key} "${CMAKE_MATCH_1}5")
    elseif("\n${DEFAULTS_TEXT}\n" MATCHES "[\r\n]${key}[ \t]*=[ \t]*([2-9]|[1-4][0-9]|50)x[ \t]*[\r\n]")
        set(DEFAULT_${key} "${CMAKE_MATCH_1}0")
    else()
        message(FATAL_ERROR "defaults.txt must contain ${key} with the value default or a factor from 0x to 50x, in steps of 0.1 below 1x and 0.5 above it.")
    endif()
endforeach()

# The density of the traffic is the text default, or 0x to 10x in steps of 0.1.
if("\n${DEFAULTS_TEXT}\n" MATCHES "[\r\n]TrafficDensity[ \t]*=[ \t]*default[ \t]*[\r\n]")
    set(DEFAULT_TrafficDensity 10)
elseif("\n${DEFAULTS_TEXT}\n" MATCHES "[\r\n]TrafficDensity[ \t]*=[ \t]*([0-9])[.]([1-9])x[ \t]*[\r\n]")
    math(EXPR DEFAULT_TrafficDensity "${CMAKE_MATCH_1} * 10 + ${CMAKE_MATCH_2}")
elseif("\n${DEFAULTS_TEXT}\n" MATCHES "[\r\n]TrafficDensity[ \t]*=[ \t]*([02-9]|10)x[ \t]*[\r\n]")
    math(EXPR DEFAULT_TrafficDensity "${CMAKE_MATCH_1} * 10")
else()
    message(FATAL_ERROR "defaults.txt must contain TrafficDensity with the value default or a factor from 0x to 10x in steps of 0.1.")
endif()

# The frequency of the road events is the text default, or 0x to 5x in steps of 0.1.
foreach(key EventAccidents EventRoadworks EventPolice EventBarriers EventDebris EventCity EventSky)
    if("\n${DEFAULTS_TEXT}\n" MATCHES "[\r\n]${key}[ \t]*=[ \t]*default[ \t]*[\r\n]")
        set(DEFAULT_${key} 10)
    elseif("\n${DEFAULTS_TEXT}\n" MATCHES "[\r\n]${key}[ \t]*=[ \t]*([0-4])[.]([1-9])x[ \t]*[\r\n]")
        math(EXPR DEFAULT_${key} "${CMAKE_MATCH_1} * 10 + ${CMAKE_MATCH_2}")
    elseif("\n${DEFAULTS_TEXT}\n" MATCHES "[\r\n]${key}[ \t]*=[ \t]*([02-5])x[ \t]*[\r\n]")
        math(EXPR DEFAULT_${key} "${CMAKE_MATCH_1} * 10")
    else()
        message(FATAL_ERROR "defaults.txt must contain ${key} with the value default or a factor from 0x to 5x in steps of 0.1.")
    endif()
endforeach()

# The sensitivity of the passengers is the text default, or 0x to 2x in steps of 0.05.
foreach(key PassengerGForce PassengerDelay PassengerSpeed PassengerOffences PassengerCollisions)
    if("\n${DEFAULTS_TEXT}\n" MATCHES "[\r\n]${key}[ \t]*=[ \t]*default[ \t]*[\r\n]")
        set(DEFAULT_${key} 100)
    elseif("\n${DEFAULTS_TEXT}\n" MATCHES "[\r\n]${key}[ \t]*=[ \t]*([02])x[ \t]*[\r\n]")
        math(EXPR DEFAULT_${key} "${CMAKE_MATCH_1} * 100")
    elseif("\n${DEFAULTS_TEXT}\n" MATCHES "[\r\n]${key}[ \t]*=[ \t]*([01])[.](0|[0-9]5|[1-9])x[ \t]*[\r\n]")
        string(SUBSTRING "${CMAKE_MATCH_2}0" 0 2 hundredths)
        math(EXPR DEFAULT_${key} "${CMAKE_MATCH_1}${hundredths} + 0")
    else()
        message(FATAL_ERROR "defaults.txt must contain ${key} with the value default or a factor from 0x to 2x in steps of 0.05.")
    endif()
endforeach()

# The colors of the lights are the text default, or a hue from 0 to 359 and a saturation from 0
# to 100, for example 210,80.
foreach(key DaytimeLightColor AmbientLightColor BeaconColor)
    if("\n${DEFAULTS_TEXT}\n" MATCHES "[\r\n]${key}[ \t]*=[ \t]*default[ \t]*[\r\n]")
        set(DEFAULT_${key} "")
    elseif("\n${DEFAULTS_TEXT}\n" MATCHES
            "[\r\n]${key}[ \t]*=[ \t]*([0-9]|[1-9][0-9]|[12][0-9][0-9]|3[0-5][0-9]),([0-9]|[1-9][0-9]|100)[ \t]*[\r\n]")
        set(DEFAULT_${key} "true, ${CMAKE_MATCH_1}, ${CMAKE_MATCH_2}")
    else()
        message(FATAL_ERROR "defaults.txt must contain ${key} with the value default or a value such as 210,80.")
    endif()
endforeach()

# The colors of the map and of the road barriers also have a brightness from 0 to 100, for example 210,80,60.
foreach(key NavigationRoadColor NavigationRoadColor2 NavigationRouteColor NavigationRouteColor2 NavigationArrowColor
        NavigationBackgroundColor NavigationNightRoadColor NavigationNightRoadColor2 NavigationNightRouteColor NavigationNightRouteColor2
        NavigationNightArrowColor NavigationNightBackgroundColor
        NavigationPavedAreaColor NavigationPavedAreaColor2 NavigationBuildingColor NavigationBuildingColor2
        NavigationGreenAreaColor NavigationGreenAreaColor2
        NavigationNightPavedAreaColor NavigationNightPavedAreaColor2 NavigationNightBuildingColor
        NavigationNightBuildingColor2 NavigationNightGreenAreaColor NavigationNightGreenAreaColor2
        RoadBarrierColor)
    if("\n${DEFAULTS_TEXT}\n" MATCHES "[\r\n]${key}[ \t]*=[ \t]*default[ \t]*[\r\n]")
        set(DEFAULT_${key} "")
    elseif("\n${DEFAULTS_TEXT}\n" MATCHES
            "[\r\n]${key}[ \t]*=[ \t]*([0-9]|[1-9][0-9]|[12][0-9][0-9]|3[0-5][0-9]),([0-9]|[1-9][0-9]|100),([0-9]|[1-9][0-9]|100)[ \t]*[\r\n]")
        set(DEFAULT_${key} "true, ${CMAKE_MATCH_1}, ${CMAKE_MATCH_2}, ${CMAKE_MATCH_3}")
    else()
        message(FATAL_ERROR "defaults.txt must contain ${key} with the value default or a value such as 210,80,60.")
    endif()
endforeach()

# A step of a hotkey for the wipers in tenths of a stage, from 0.1 to 1.0.
if("\n${DEFAULTS_TEXT}\n" MATCHES "[\r\n]WiperStep[ \t]*=[ \t]*0[.]([1-9])[ \t]*[\r\n]")
    set(DEFAULT_WiperStep "${CMAKE_MATCH_1}")
elseif("\n${DEFAULTS_TEXT}\n" MATCHES "[\r\n]WiperStep[ \t]*=[ \t]*1[.]0[ \t]*[\r\n]")
    set(DEFAULT_WiperStep 10)
else()
    message(FATAL_ERROR "defaults.txt must contain WiperStep with a value from 0.1 to 1.0 in steps of 0.1.")
endif()

# Modifiers and one key, for example Ctrl+F8.
if(NOT "\n${DEFAULTS_TEXT}\n" MATCHES "[\r\n]Hotkey[ \t]*=[ \t]*((Ctrl[+])?(Shift[+])?(Alt[+])?)(F[1-9]|F1[0-9]|F2[0-4]|[A-Z0-9]|Insert|Delete|Home|End)[ \t]*[\r\n]")
    message(FATAL_ERROR "defaults.txt must contain Hotkey with a value such as Ctrl+F8.")
endif()
set(modifiers "${CMAKE_MATCH_1}")
set(key "${CMAKE_MATCH_5}")
if((key MATCHES "^[A-Z0-9]$" AND NOT modifiers MATCHES "Ctrl|Alt") OR (key STREQUAL "F4" AND modifiers MATCHES "Alt"))
    message(FATAL_ERROR "The Hotkey in defaults.txt cannot be used.")
endif()
set(DEFAULT_HOTKEY_MODIFIERS "0")
foreach(modifier Ctrl:control Shift:shift Alt:alt)
    string(REPLACE ":" ";" modifier "${modifier}")
    list(GET modifier 0 name)
    list(GET modifier 1 constant)
    if(modifiers MATCHES "${name}")
        string(APPEND DEFAULT_HOTKEY_MODIFIERS " | settings::modifier_${constant}")
    endif()
endforeach()
if(key MATCHES "^[A-Z0-9]$")
    set(DEFAULT_HOTKEY_KEY "'${key}'")
else()
    string(TOUPPER "VK_${key}" DEFAULT_HOTKEY_KEY)
endif()
configure_file(src/settings/defaults.h.in "${CMAKE_CURRENT_BINARY_DIR}/generated/defaults.h" @ONLY)

add_library(TruckerToolbox SHARED
    src/truckertoolbox.cpp
    src/game/controllers.cpp
    src/game/gameinput.cpp
    src/game/dlc.cpp
    src/gameplay/drunk.cpp
    src/gameplay/interior.cpp
    src/gameplay/jobcatalog.cpp
    src/gameplay/jobs.cpp
    src/gameplay/mapmode.cpp
    src/gameplay/mapselection.cpp
    src/gameplay/passengers.cpp
    src/gameplay/rewards.cpp
    src/gameplay/roadblocks.cpp
    src/gameplay/roadevents.cpp
    src/gameplay/tollgates.cpp
    src/gameplay/traffic.cpp
    src/gameplay/vehiclemodel.cpp
    src/gameplay/walking.cpp
    src/graphics/ambientlights.cpp
    src/graphics/barriers.cpp
    src/graphics/beacons.cpp
    src/graphics/cabwall.cpp
    src/graphics/corneringlights.cpp
    src/graphics/daytimelights.cpp
    src/graphics/headlights.cpp
    src/graphics/leveling.cpp
    src/graphics/maparrow.cpp
    src/graphics/mapcolors.cpp
    src/graphics/mapzoom.cpp
    src/graphics/matrixlights.cpp
    src/graphics/mirrors.cpp
    src/graphics/mirrorwidgets.cpp
    src/graphics/navigation.cpp
    src/graphics/reversingcamera.cpp
    src/graphics/sight.cpp
    src/graphics/vegetation.cpp
    src/languages/languages.cpp
    src/menu/colorpicker.cpp
    src/menu/common.cpp
    src/menu/designer.cpp
    src/menu/drawing.cpp
    src/menu/extrawindow.cpp
    src/menu/menu.cpp
    src/menu/planner.cpp
    src/menu/symbols.cpp
    src/menu/tabs/gameplaytab.cpp
    src/menu/tabs/graphicstab.cpp
    src/menu/tabs/infotab.cpp
    src/menu/tabs/jobstab.cpp
    src/menu/tabs/refueltab.cpp
    src/menu/tabs/repairtab.cpp
    src/menu/tabs/settingstab.cpp
    src/menu/tabs/tuningtab.cpp
    src/menu/tabs/vehicletab.cpp
    src/menu/tabs/weathertab.cpp
    src/menu/timelapse.cpp
    src/settings/settings.cpp
    src/vehicle/gearbox.cpp
    src/vehicle/grip.cpp
    src/vehicle/protection.cpp
    src/vehicle/refueling.cpp
    src/vehicle/shifting.cpp
    src/vehicle/response.cpp
    src/vehicle/suspension.cpp
    src/vehicle/tuning.cpp
    src/vehicle/vehicle.cpp
    src/vehicle/wipers.cpp
    src/weather/gameclock.cpp
    src/weather/snow.cpp
    src/widget/archive.cpp
    src/widget/content.cpp
    src/widget/navi.cpp
    src/widget/painter.cpp
    src/widget/surface.cpp
    src/widget/telemetry.cpp
    src/widget/units.cpp
    src/widget/widget.cpp
)

set_target_properties(TruckerToolbox PROPERTIES
    WINDOWS_EXPORT_ALL_SYMBOLS ON
)

target_compile_definitions(TruckerToolbox PRIVATE
    TRUCKERTOOLBOX_EXPORTS
    TRUCKERTOOLBOX_VERSION="${TRUCKERTOOLBOX_VERSION}"
)
# The names in info.txt may contain any characters.
target_compile_options(TruckerToolbox PRIVATE /utf-8)
target_include_directories(TruckerToolbox PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
target_include_directories(TruckerToolbox PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>"
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/SDK/include>"
)
