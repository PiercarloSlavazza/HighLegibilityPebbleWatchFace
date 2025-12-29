#include <pebble.h>
#include <ctype.h>
#include "settings.h"
#include "weather.h"
#include "sidebar.h"
// sidebar_widgets.h no longer used (only battery)
#include "util.h"
// Simplified sidebar: only battery percentage in bold
static void updateBatterySidebar(Layer *l, GContext* ctx) {
  GRect bounds = layer_get_bounds(l);
  // background
  graphics_context_set_fill_color(ctx, globalSettings.sidebarColor);
  graphics_fill_rect(ctx, bounds, 0, GCornerNone);
  // battery percent
  BatteryChargeState chargeState = battery_state_service_peek();
  uint8_t pct = (chargeState.charge_percent > 0) ? chargeState.charge_percent : 5;
  static char buf[6];
  snprintf(buf, sizeof(buf), "%d%%", pct);
  graphics_context_set_text_color(ctx, globalSettings.sidebarTextColor);
  GFont font = fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD);
  // center text vertically and horizontally
  GRect textBox = GRect(0,
                       (bounds.size.h - 24) / 2,
                       bounds.size.w,
                       24);
  graphics_draw_text(ctx,
                     buf,
                     font,
                     textBox,
                     GTextOverflowModeFill,
                     GTextAlignmentCenter,
                     NULL);
}

#define V_PADDING_DEFAULT 8
#define V_PADDING_COMPACT 4

#define H_PADDING_DEFAULT 4
#define HORIZONTAL_BAR_HEIGHT FIXED_WIDGET_HEIGHT
#define RECT_WIDGETS_XOFFSET ((ACTION_BAR_WIDTH - 30) / 2)

static GRect screen_rect;
static Layer* sidebarLayer;

#ifdef PBL_ROUND
  static Layer* sidebarLayer2;
#endif

static bool isAutoBatteryShown(void) {
  if(!globalSettings.disableAutobattery) {
    BatteryChargeState chargeState = battery_state_service_peek();

    if(globalSettings.enableAutoBatteryWidget) {
      if(chargeState.charge_percent <= 10 || chargeState.is_charging) {
        return true;
      }
    }
  }
  return false;
}

#ifdef PBL_ROUND
// returns the best candidate widget for replacement by the auto battery
// or the disconnection icon
static int getReplacableWidget(void) {
  if(globalSettings.widgets[0] == EMPTY) {
    return 0;
  } else if(globalSettings.widgets[2] == EMPTY) {
    return 2;
  }

  if(globalSettings.widgets[0] == WEATHER_CURRENT || globalSettings.widgets[0] == WEATHER_FORECAST_TODAY) {
    return 0;
  } else if(globalSettings.widgets[2] == WEATHER_CURRENT || globalSettings.widgets[2] == WEATHER_FORECAST_TODAY) {
    return 2;
  }

  // if we don't have any of those things, just replace the left widget
  return 0;
}
#else
// returns the best candidate widget for replacement by the auto battery
// or the disconnection icon
static int getReplacableWidget(void) {
  // if any widgets are empty, it's an obvious choice
  for(int i = 0; i < 3; i++) {
    if(globalSettings.widgets[i] == EMPTY) {
      return i;
    }
  }

  // use widget 4 only if bottom or top widget is used
  if(globalSettings.widgets[3] == EMPTY &&
     (globalSettings.sidebarLocation == BOTTOM || globalSettings.sidebarLocation == TOP)) {
    return 3;
  }

  // are there any bluetooth-enabled widgets? if so, they're the second-best
  // candidates
  for(int i = 0; i < 4; i++) {
    if(globalSettings.widgets[i] == WEATHER_CURRENT || globalSettings.widgets[i] == WEATHER_FORECAST_TODAY) {
      return i;
    }
  }

  // if we don't have any of those things, just replace the middle widget
  return 1;
}
#endif

#ifdef PBL_ROUND
static SidebarWidget getRoundSidebarWidget(int widgetNumber) {
  bool showDisconnectIcon = !bluetooth_connection_service_peek();
  bool showAutoBattery = isAutoBatteryShown();

  SidebarWidgetType displayWidget = globalSettings.widgets[widgetNumber];

  if((showAutoBattery || showDisconnectIcon) && getReplacableWidget() == widgetNumber) {
    if(showAutoBattery) {
      displayWidget = BATTERY_METER;
    } else if(showDisconnectIcon) {
      displayWidget = BLUETOOTH_DISCONNECT;
    }
  }

  return getSidebarWidgetByType(displayWidget);
}

static void drawRoundSidebar(GContext* ctx, GRect bgBounds, SidebarWidget widget, int widgetXPosition, int widgetYPosition, int widgetXOffset) {
  graphics_context_set_fill_color(ctx, globalSettings.sidebarColor);

  graphics_fill_radial(ctx,
                       bgBounds,
                       GOvalScaleModeFillCircle,
                       100,
                       DEG_TO_TRIGANGLE(0),
                       TRIG_MAX_ANGLE);

  graphics_context_set_text_color(ctx, globalSettings.sidebarTextColor);
  SidebarWidgets_xOffset = widgetXOffset;

  widget.draw(ctx, widgetXPosition, widgetYPosition);
}

static GRect getRoundSidebarBounds1(void) {
  if(globalSettings.sidebarLocation == RIGHT || globalSettings.sidebarLocation == LEFT) {
    return GRect(0, 0, 40, screen_rect.size.h);
  } else if(globalSettings.sidebarLocation == BOTTOM || globalSettings.sidebarLocation == TOP) {
    return GRect(0, 0, screen_rect.size.w, HORIZONTAL_BAR_HEIGHT );
  }else {
    return GRect(0, 0, 0, 0);
  }
}

static GRect getRoundSidebarBounds2(void) {
  if(globalSettings.sidebarLocation == RIGHT || globalSettings.sidebarLocation == LEFT) {
    return GRect(screen_rect.size.w - 40, 0, 40, screen_rect.size.h);
  } else if(globalSettings.sidebarLocation == BOTTOM || globalSettings.sidebarLocation == TOP) {
    return GRect(0, screen_rect.size.h - HORIZONTAL_BAR_HEIGHT, screen_rect.size.w, HORIZONTAL_BAR_HEIGHT);
  }else {
    return GRect(0, 0, 0, 0);
  }
}

static void updateRoundSidebarRight(Layer *l, GContext* ctx) {
  GRect bounds = layer_get_bounds(l);
  GRect bgBounds = GRect(bounds.origin.x, bounds.size.h / -2, bounds.size.h * 2, bounds.size.h * 2);

  SidebarWidget widget = getRoundSidebarWidget(2);

  // calculate center position of the widget
  int widgetYPosition = bgBounds.size.h / 4 - widget.getHeight() / 2;

  drawRoundSidebar(ctx, bgBounds, widget, 0, widgetYPosition, 3);
}

static void updateRoundSidebarLeft(Layer *l, GContext* ctx) {
  GRect bounds = layer_get_bounds(l);
  GRect bgBounds = GRect(bounds.origin.x - bounds.size.h * 2 + bounds.size.w, bounds.size.h / -2, bounds.size.h * 2, bounds.size.h * 2);

  SidebarWidget widget = getRoundSidebarWidget(0);

  // calculate center position of the widget
  int widgetYPosition = bgBounds.size.h / 4 - widget.getHeight() / 2;

  drawRoundSidebar(ctx, bgBounds, widget, 0, widgetYPosition, 7);
}

static void updateRoundSidebarBottom(Layer *l, GContext* ctx) {
  GRect bounds = layer_get_bounds(l);
  GRect bgBounds = GRect(bounds.size.w / -2, bounds.origin.y, bounds.size.w * 2, bounds.size.w * 2);

  SidebarWidget widget = getRoundSidebarWidget(2);

  // use compact mode and fixed height for bottom and top widget
  SidebarWidgets_useCompactMode = true;
  SidebarWidgets_fixedHeight = true;

  // calculate center position of the widget
  int widgetXPosition = bgBounds.size.w / 4 - ACTION_BAR_WIDTH / 2;
  int widgetYPosition = (HORIZONTAL_BAR_HEIGHT - widget.getHeight()) / 2;

  drawRoundSidebar(ctx, bgBounds, widget, widgetXPosition, widgetYPosition, 5);
}

static void updateRoundSidebarTop(Layer *l, GContext* ctx) {
  GRect bounds = layer_get_bounds(l);
  GRect bgBounds = GRect(bounds.size.w / -2, bounds.origin.y - bounds.size.w * 2 + bounds.size.h, bounds.size.w * 2, bounds.size.w * 2);

  SidebarWidget widget = getRoundSidebarWidget(0);

  // use compact mode and fixed height for bottom and top widget
  SidebarWidgets_useCompactMode = true;
  SidebarWidgets_fixedHeight = true;

  // calculate center position of the widget
  int widgetXPosition = bgBounds.size.w / 4 - ACTION_BAR_WIDTH / 2;
  int widgetYPosition = (HORIZONTAL_BAR_HEIGHT - widget.getHeight()) / 2;

  drawRoundSidebar(ctx, bgBounds, widget, widgetXPosition, widgetYPosition, 5);
}

static void updateRoundSidebar1(Layer *l, GContext* ctx) {
  // Only show battery percentage
  updateBatterySidebar(l, ctx);
}

static void updateRoundSidebar2(Layer *l, GContext* ctx) {
  // Only show battery percentage
  updateBatterySidebar(l, ctx);
}

#else

static GRect getRectSidebarBounds(void) {
  if(globalSettings.sidebarLocation == RIGHT) {
    return GRect(screen_rect.size.w - ACTION_BAR_WIDTH, 0, ACTION_BAR_WIDTH, screen_rect.size.h);
  } else if(globalSettings.sidebarLocation == LEFT) {
    return GRect(0, 0, ACTION_BAR_WIDTH, screen_rect.size.h);
  } else if(globalSettings.sidebarLocation == BOTTOM) {
    return GRect(0, screen_rect.size.h - HORIZONTAL_BAR_HEIGHT, screen_rect.size.w, HORIZONTAL_BAR_HEIGHT);
  } else if(globalSettings.sidebarLocation == TOP) {
    return GRect(0, 0, screen_rect.size.w, HORIZONTAL_BAR_HEIGHT);
  }else {
    return GRect(0, 0, 0, 0);
  }
}

static void updateRectSidebar(Layer *l, GContext* ctx) {
  // Only show battery percentage
  updateBatterySidebar(l, ctx);
}
#endif

void Sidebar_init(Window* window) {
  // init the sidebar layer
  screen_rect = layer_get_bounds(window_get_root_layer(window));
  GRect bounds;

  #ifdef PBL_ROUND
    GRect bounds2;

    bounds = getRoundSidebarBounds1();
    bounds2 = getRoundSidebarBounds2();
  #else
    bounds = getRectSidebarBounds();
  #endif

  // init the widgets
  SidebarWidgets_init();

  sidebarLayer = layer_create(bounds);
  layer_add_child(window_get_root_layer(window), sidebarLayer);

  #ifdef PBL_ROUND
    sidebarLayer2 = layer_create(bounds2);
    layer_add_child(window_get_root_layer(window), sidebarLayer2);
    // both layers draw only battery percentage
    layer_set_update_proc(sidebarLayer, updateBatterySidebar);
    layer_set_update_proc(sidebarLayer2, updateBatterySidebar);
  #else
    // draw only battery percentage
    layer_set_update_proc(sidebarLayer, updateBatterySidebar);
  #endif
}

void Sidebar_deinit(void) {
  layer_destroy(sidebarLayer);

  #ifdef PBL_ROUND
    layer_destroy(sidebarLayer2);
  #endif

  SidebarWidgets_deinit();
}

void Sidebar_set_layer(void) {
  #ifdef PBL_ROUND
    // reposition the sidebar if needed
    layer_set_frame(sidebarLayer, getRoundSidebarBounds1());
    layer_set_frame(sidebarLayer2, getRoundSidebarBounds2());

    if(globalSettings.sidebarLocation == NONE) {
      layer_set_hidden(sidebarLayer, true);
      layer_set_hidden(sidebarLayer2, true);
    } else {
      layer_set_hidden(sidebarLayer, false);
      layer_set_hidden(sidebarLayer2, false);
    }
  #else
    // reposition the sidebar if needed
    layer_set_frame(sidebarLayer, getRectSidebarBounds());

    if(globalSettings.sidebarLocation == NONE) {
      layer_set_hidden(sidebarLayer, true);
    } else {
      layer_set_hidden(sidebarLayer, false);
    }
  #endif

  SidebarWidgets_updateFonts();
}

void Sidebar_redraw(void) {
  // redraw the layer
  layer_mark_dirty(sidebarLayer);

  #ifdef PBL_ROUND
    layer_mark_dirty(sidebarLayer2);
  #endif
}

#ifndef PBL_ROUND
void Sidebar_set_hidden(bool hide) {
  layer_set_hidden(sidebarLayer, hide);
}
#endif
