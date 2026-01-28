#ifndef UI_SETTINGS_WIFI_H
#define UI_SETTINGS_WIFI_H

#include "lvgl.h"
#include "constants.h"
#include "UI_helper.h"
#include "lang.h"
#include "globals.h"
#include "graphical.h"
#include "src/params/params.h"

void ui_settings_show(void);

static lv_obj_t *dropdown_priority = NULL;
static lv_obj_t *ta_ssid = NULL;
static lv_obj_t *ta_password = NULL;
static int current_priority = 0;

// Backup pour Cancel - allouees en PSRAM
static char *wifi_backup_ssid[4] = { NULL, NULL, NULL, NULL };
static char *wifi_backup_pass[4] = { NULL, NULL, NULL, NULL };

// Sauvegarder params actuels pour Cancel
static void backup_wifi_data(void) {
  for (int i = 0; i < 4; i++) {
    // Liberer ancien backup
    if (wifi_backup_ssid[i]) {
      heap_caps_free(wifi_backup_ssid[i]);
      wifi_backup_ssid[i] = NULL;
    }
    if (wifi_backup_pass[i]) {
      heap_caps_free(wifi_backup_pass[i]);
      wifi_backup_pass[i] = NULL;
    }

    // Copier params actuels
    wifi_backup_ssid[i] = psram_strdup(psram_str_get(params.wifi_ssid[i]));
    wifi_backup_pass[i] = psram_strdup(psram_str_get(params.wifi_password[i]));
  }

  DEBUG_LOG("WiFi data backed up");
}

// Restaurer params depuis backup (pour Cancel)
static void restore_wifi_data(void) {
  for (int i = 0; i < 4; i++) {
    psram_str_set(&params.wifi_ssid[i], wifi_backup_ssid[i]);
    psram_str_set(&params.wifi_password[i], wifi_backup_pass[i]);
  }

  DEBUG_LOG("WiFi data restored from backup");
}

// Liberer backup
static void free_wifi_backup(void) {
  for (int i = 0; i < 4; i++) {
    if (wifi_backup_ssid[i]) {
      heap_caps_free(wifi_backup_ssid[i]);
      wifi_backup_ssid[i] = NULL;
    }
    if (wifi_backup_pass[i]) {
      heap_caps_free(wifi_backup_pass[i]);
      wifi_backup_pass[i] = NULL;
    }
  }
}

// Sauvegarder champs actuels dans params
static void save_current_fields_to_params(void) {
  if (ta_ssid && ta_password) {
    const char *ssid = lv_textarea_get_text(ta_ssid);
    const char *pass = lv_textarea_get_text(ta_password);

    // Supprimer espaces et sauvegarder directement dans params
    String ssid_str = String(ssid);
    ssid_str.trim();
    psram_str_set(&params.wifi_ssid[current_priority], ssid_str.c_str());

    String pass_str = String(pass);
    pass_str.trim();
    psram_str_set(&params.wifi_password[current_priority], pass_str.c_str());

    DEBUG_LOGF("Priority %d saved: SSID='%s' (len=%d), Pass len=%d\n",
                current_priority + 1,
                psram_str_get(params.wifi_ssid[current_priority]),
                strlen(psram_str_get(params.wifi_ssid[current_priority])),
                strlen(psram_str_get(params.wifi_password[current_priority])));
  }
}

// Charger params dans champs
static void load_current_priority_to_fields(void) {
  if (ta_ssid && ta_password) {
    lv_textarea_set_text(ta_ssid, psram_str_get(params.wifi_ssid[current_priority]));
    lv_textarea_set_text(ta_password, psram_str_get(params.wifi_password[current_priority]));
  }
}

// Callbacks
static void dropdown_wifi_event_cb(lv_event_t *e) {
  lv_event_code_t code = lv_event_get_code(e);
  if (code == LV_EVENT_VALUE_CHANGED) {
    save_current_fields_to_params();
    current_priority = lv_dropdown_get_selected(dropdown_priority);
    load_current_priority_to_fields();

    DEBUG_LOGF("Priority changed to: %d\n", current_priority + 1);
  }
}

// Utilise ui_textarea_focus_cb et ui_keyboard_common_event_cb de UI_helper.h

static void btn_save_wifi_cb(lv_event_t *e) {
  DEBUG_LOG("Save WiFi data clicked");
  save_current_fields_to_params();
  params_save_wifi();
  free_wifi_backup();
  DEBUG_LOG("WiFi settings saved to NVS");
  ui_settings_show();
}

static void btn_cancel_wifi_cb(lv_event_t *e) {
  DEBUG_LOG("Cancel WiFi settings clicked");
  restore_wifi_data();
  free_wifi_backup();
  ui_settings_show();
}

void ui_settings_wifi_init(void) {
  const TextStrings *txt = get_text();

  // Backup params au debut
  backup_wifi_data();
  current_priority = 0;

  lv_obj_t *main_frame = ui_create_black_screen_with_frame(3, UI_RADIUS_LARGE, &current_screen);
  ui_create_main_frame(main_frame, false, txt->wifi_settings);

  // Ligne Priorite
  lv_obj_t *priority_row = ui_create_form_row(main_left, txt->wifi_priority, 140, lv_color_hex(UI_COLOR_BTN_RESET));

  dropdown_priority = lv_dropdown_create(priority_row);
  lv_dropdown_set_options(dropdown_priority, "Priorite 1\nPriorite 2\nPriorite 3\nPriorite 4");
  lv_obj_set_width(dropdown_priority, UI_TEXTAREA_W);
  lv_obj_set_style_bg_color(dropdown_priority, lv_color_hex(UI_COLOR_CONTROL_BG), 0);
  lv_obj_set_style_text_color(dropdown_priority, lv_color_white(), 0);
  lv_obj_set_style_text_font(dropdown_priority, UI_FONT_NORMAL, 0);
  lv_obj_add_event_cb(dropdown_priority, dropdown_wifi_event_cb, LV_EVENT_ALL, NULL);

  // Ligne SSID
  lv_obj_t *ssid_row = ui_create_form_row(main_left, txt->wifi_ssid, 140, lv_color_hex(UI_COLOR_PRIMARY));
  ta_ssid = ui_create_textarea(ssid_row, UI_TEXTAREA_W, UI_TEXTAREA_H, 32, true);
  lv_obj_add_event_cb(ta_ssid, ui_textarea_focus_cb, LV_EVENT_FOCUSED, NULL);

  // Ligne Password
  lv_obj_t *password_row = ui_create_form_row(main_left, txt->wifi_password, 140, lv_color_hex(UI_COLOR_PRIMARY));
  ta_password = ui_create_textarea(password_row, UI_TEXTAREA_W, UI_TEXTAREA_H, 32, true);
  lv_obj_add_event_cb(ta_password, ui_textarea_focus_cb, LV_EVENT_FOCUSED, NULL);

  // Clavier
  if (!keyboard) {
    keyboard = ui_create_keyboard(main_frame);
    lv_obj_add_event_cb(keyboard, ui_keyboard_common_event_cb, LV_EVENT_ALL, NULL);
  }

  // Bouton Save
  lv_obj_t *btn_save_wifi = ui_create_button(btn_container, txt->save, LV_SYMBOL_SAVE, lv_color_hex(UI_COLOR_BTN_START),
                                             UI_BTN_PRESTART_W, UI_BTN_PRESTART_H, UI_FONT_SMALL, UI_FONT_NORMAL, btn_save_wifi_cb,
                                             NULL, (lv_align_t)0, NULL, NULL);

  // Bouton Cancel
  lv_obj_t *btn_cancel_wifi = ui_create_button(btn_container, txt->cancel, LV_SYMBOL_BACKSPACE, lv_color_hex(UI_COLOR_BTN_CANCEL),
                                               UI_BTN_PRESTART_W, UI_BTN_PRESTART_H, UI_FONT_SMALL, UI_FONT_NORMAL, btn_cancel_wifi_cb,
                                               NULL, (lv_align_t)0, NULL, NULL);

  // Charger la priorite 0
  load_current_priority_to_fields();

  DEBUG_LOG("WiFi settings screen initialized");
}

void ui_settings_wifi_show(void) {
  // Sauvegarder ancien ecran
  lv_obj_t *old_screen = lv_scr_act();

  if (lvgl_port_lock(-1)) {
    // Creer nouvel ecran
    current_screen = lv_obj_create(NULL);

    ui_settings_wifi_init();
    lv_screen_load(current_screen);
    force_full_refresh();
    lvgl_port_unlock();
  }

  // Detruire ancien ecran
  if (old_screen != current_screen && old_screen != NULL) {
    lv_obj_del(old_screen);
    DEBUG_LOG("[UI] Old screen deleted");
  }
}

#endif