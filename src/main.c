/**
 * HP 16C Programmer's Calculator Clone
 * GTK4 GUI
 */

#include "engine.h"
#include <gtk/gtk.h>

/* Global calculator and widgets */
static Calculator calc;
static GtkWidget *display_label;
static GtkWidget *status_label;
static char shift_mode = 0; /* 'f' or 'g' or 0 */
static char *pending_op = NULL;

/* Colors */
#define GOLD_CSS "background: #D4A017; color: black;"
#define BLUE_CSS "background: #00BFFF; color: black;"
#define RED_CSS "background: #8B0000; color: white;"
#define LCD_CSS                                                                \
  "background: #1a2a1a; color: #7CFC00; font-family: monospace; font-size: "   \
  "28px; font-weight: bold;"
#define STATUS_CSS                                                             \
  "background: #1a2a1a; color: #7CFC00; font-family: monospace; font-size: "   \
  "11px;"

static void update_display(void) {
  char buf[128];
  if (pending_op) {
    snprintf(buf, sizeof(buf), "%s _", pending_op);
  } else {
    calc_get_display(&calc, buf, sizeof(buf));
  }
  gtk_label_set_text(GTK_LABEL(display_label), buf);

  /* Status */
  char status[128] = "";
  const char *base_str = calc.base == BASE_HEX   ? "HEX"
                         : calc.base == BASE_DEC ? "DEC"
                         : calc.base == BASE_OCT ? "OCT"
                                                 : "BIN";
  snprintf(status, sizeof(status), "%s %db%s%s%s", base_str, calc.word_size,
           calc.carry ? " C" : "", calc.prgm_mode ? " PRGM" : "",
           shift_mode == 'f'   ? " f"
           : shift_mode == 'g' ? " g"
                               : "");
  gtk_label_set_text(GTK_LABEL(status_label), status);
}

static void execute_function(const char *func);

static void handle_button(const char *main, const char *f_txt,
                          const char *g_txt) {
  /* Handle shift mode */
  if (shift_mode) {
    const char *func = (shift_mode == 'f') ? f_txt : g_txt;
    if (func && func[0]) {
      execute_function(func);
    }
    shift_mode = 0;
    update_display();
    return;
  }

  /* Handle pending operation */
  if (pending_op) {
    int digit = -1;
    if (main[0] >= '0' && main[0] <= '9')
      digit = main[0] - '0';
    else if (main[0] >= 'A' && main[0] <= 'F')
      digit = main[0] - 'A' + 10;

    if (digit >= 0) {
      if (strcmp(pending_op, "STO") == 0)
        calc_sto(&calc, digit);
      else if (strcmp(pending_op, "RCL") == 0)
        calc_rcl(&calc, digit);
      else if (strcmp(pending_op, "SB") == 0)
        calc_set_bit(&calc, digit);
      else if (strcmp(pending_op, "CB") == 0)
        calc_clear_bit(&calc, digit);
      free(pending_op);
      pending_op = NULL;
      update_display();
      return;
    }
  }

  execute_function(main);
  update_display();
}

static void execute_function(const char *func) {
  /* Digits */
  if (strlen(func) == 1) {
    if (func[0] >= '0' && func[0] <= '9') {
      calc_append_digit(&calc, func[0] - '0');
      return;
    }
    if (func[0] >= 'A' && func[0] <= 'F') {
      calc_append_digit(&calc, func[0] - 'A' + 10);
      return;
    }
  }

  /* Arithmetic */
  if (strcmp(func, "+") == 0)
    calc_add(&calc);
  else if (strcmp(func, "-") == 0)
    calc_sub(&calc);
  else if (strcmp(func, "×") == 0)
    calc_mul(&calc);
  else if (strcmp(func, "÷") == 0)
    calc_div(&calc);
  else if (strcmp(func, "CHS") == 0)
    calc_chs(&calc);
  else if (strcmp(func, "RMD") == 0)
    calc_remainder(&calc);
  else if (strcmp(func, "ABS") == 0)
    calc_abs(&calc);

  /* Stack */
  else if (strcmp(func, "ENTER") == 0)
    calc_enter(&calc);
  else if (strcmp(func, "R↓") == 0)
    calc_roll_down(&calc);
  else if (strcmp(func, "R↑") == 0)
    calc_roll_up(&calc);
  else if (strcmp(func, "x⇄y") == 0)
    calc_swap_xy(&calc);
  else if (strcmp(func, "CLx") == 0)
    calc_clear_x(&calc);
  else if (strcmp(func, "LSTx") == 0)
    calc_rcl_last_x(&calc);
  else if (strcmp(func, "BSP") == 0)
    calc_backspace(&calc);

  /* Bitwise */
  else if (strcmp(func, "AND") == 0)
    calc_and(&calc);
  else if (strcmp(func, "OR") == 0)
    calc_or(&calc);
  else if (strcmp(func, "XOR") == 0)
    calc_xor(&calc);
  else if (strcmp(func, "NOT") == 0)
    calc_not(&calc);

  /* Shifts */
  else if (strcmp(func, "SL") == 0)
    calc_shift_left(&calc);
  else if (strcmp(func, "SR") == 0)
    calc_shift_right(&calc);
  else if (strcmp(func, "RL") == 0)
    calc_rotate_left(&calc);
  else if (strcmp(func, "RR") == 0)
    calc_rotate_right(&calc);
  else if (strcmp(func, "RLC") == 0)
    calc_rotate_left_carry(&calc);
  else if (strcmp(func, "RRC") == 0)
    calc_rotate_right_carry(&calc);
  else if (strcmp(func, "ASR") == 0)
    calc_asr(&calc);
  else if (strcmp(func, "LJ") == 0) { /* TODO */
  }

  /* Bit manipulation */
  else if (strcmp(func, "#B") == 0)
    calc_count_bits(&calc);
  else if (strcmp(func, "MASKL") == 0)
    calc_mask_left(&calc);
  else if (strcmp(func, "MASKR") == 0)
    calc_mask_right(&calc);

  /* Pending operations */
  else if (strcmp(func, "STO") == 0 || strcmp(func, "RCL") == 0 ||
           strcmp(func, "SB") == 0 || strcmp(func, "CB") == 0) {
    if (pending_op)
      free(pending_op);
    pending_op = strdup(func);
  }

  /* Base */
  else if (strcmp(func, "HEX") == 0)
    calc_set_base(&calc, BASE_HEX);
  else if (strcmp(func, "DEC") == 0)
    calc_set_base(&calc, BASE_DEC);
  else if (strcmp(func, "OCT") == 0)
    calc_set_base(&calc, BASE_OCT);
  else if (strcmp(func, "BIN") == 0)
    calc_set_base(&calc, BASE_BIN);

  /* Word size */
  else if (strcmp(func, "WSIZE") == 0) {
    WordSize new_size = calc.word_size == BITS_64   ? BITS_32
                        : calc.word_size == BITS_32 ? BITS_16
                        : calc.word_size == BITS_16 ? BITS_8
                                                    : BITS_64;
    calc_set_word_size(&calc, new_size);
  }

  /* Program */
  else if (strcmp(func, "R/S") == 0)
    calc_run_program(&calc);
  else if (strcmp(func, "P/R") == 0)
    calc_toggle_prgm(&calc);

  /* Shifts */
  else if (strcmp(func, "f") == 0)
    shift_mode = 'f';
  else if (strcmp(func, "g") == 0)
    shift_mode = 'g';

  /* Reset */
  else if (strcmp(func, "ON") == 0) {
    calc_init(&calc);
    shift_mode = 0;
    if (pending_op) {
      free(pending_op);
      pending_op = NULL;
    }
  }
}

/* Button data */
typedef struct {
  const char *main;
  const char *f_txt;
  const char *g_txt;
} ButtonDef;

static void on_button_clicked(GtkWidget *widget, gpointer data) {
  ButtonDef *btn = (ButtonDef *)data;
  handle_button(btn->main, btn->f_txt, btn->g_txt);
}

static GtkWidget *create_calc_button(ButtonDef *def, GtkCssProvider *provider) {
  GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);

  /* F label (gold) */
  GtkWidget *f_label = gtk_label_new(def->f_txt ? def->f_txt : "");
  GtkStyleContext *ctx = gtk_widget_get_style_context(f_label);
  gtk_style_context_add_provider(ctx, GTK_STYLE_PROVIDER(provider),
                                 GTK_STYLE_PROVIDER_PRIORITY_USER);
  gtk_widget_add_css_class(f_label, "f-label");
  gtk_box_append(GTK_BOX(vbox), f_label);

  /* Main button */
  GtkWidget *button = gtk_button_new_with_label(def->main);
  gtk_widget_set_size_request(button, 38, 36);
  g_signal_connect(button, "clicked", G_CALLBACK(on_button_clicked), def);

  /* Special button colors */
  if (strcmp(def->main, "ON") == 0) {
    gtk_widget_add_css_class(button, "on-button");
  } else if (strcmp(def->main, "f") == 0) {
    gtk_widget_add_css_class(button, "f-button");
  } else if (strcmp(def->main, "g") == 0) {
    gtk_widget_add_css_class(button, "g-button");
  }

  gtk_box_append(GTK_BOX(vbox), button);

  /* G label (blue) */
  GtkWidget *g_label = gtk_label_new(def->g_txt ? def->g_txt : "");
  ctx = gtk_widget_get_style_context(g_label);
  gtk_style_context_add_provider(ctx, GTK_STYLE_PROVIDER(provider),
                                 GTK_STYLE_PROVIDER_PRIORITY_USER);
  gtk_widget_add_css_class(g_label, "g-label");
  gtk_box_append(GTK_BOX(vbox), g_label);

  return vbox;
}

static void activate(GtkApplication *app, gpointer user_data) {
  calc_init(&calc);

  GtkWidget *window = gtk_application_window_new(app);
  gtk_window_set_title(GTK_WINDOW(window), "HP 16C");
  gtk_window_set_default_size(GTK_WINDOW(window), 450, 520);
  gtk_window_set_resizable(GTK_WINDOW(window), FALSE);

  /* CSS */
  GtkCssProvider *provider = gtk_css_provider_new();
  gtk_css_provider_load_from_string(
      provider,
      "window { background: #2d2d2d; }"
      ".display { background: #1a2a1a; color: #7CFC00; font-family: monospace; "
      "font-size: 28px; font-weight: bold; padding: 10px; }"
      ".status { background: #1a2a1a; color: #7CFC00; font-family: monospace; "
      "font-size: 11px; padding: 5px; }"
      ".f-label { color: #D4A017; font-size: 9px; font-weight: bold; "
      "min-height: 14px; }"
      ".g-label { color: #00BFFF; font-size: 9px; font-weight: bold; "
      "min-height: 14px; }"
      ".on-button { background: #8B0000; color: white; }"
      ".f-button { background: #D4A017; color: black; }"
      ".g-button { background: #00BFFF; color: black; }"
      "button { min-width: 36px; min-height: 34px; }");
  gtk_style_context_add_provider_for_display(gtk_widget_get_display(window),
                                             GTK_STYLE_PROVIDER(provider),
                                             GTK_STYLE_PROVIDER_PRIORITY_USER);

  GtkWidget *main_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
  gtk_widget_set_margin_start(main_box, 10);
  gtk_widget_set_margin_end(main_box, 10);
  gtk_widget_set_margin_top(main_box, 10);
  gtk_widget_set_margin_bottom(main_box, 10);
  gtk_window_set_child(GTK_WINDOW(window), main_box);

  /* Display frame */
  GtkWidget *display_frame = gtk_frame_new(NULL);
  GtkWidget *display_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
  gtk_frame_set_child(GTK_FRAME(display_frame), display_box);

  status_label = gtk_label_new("DEC 64b");
  gtk_widget_add_css_class(status_label, "status");
  gtk_label_set_xalign(GTK_LABEL(status_label), 0);
  gtk_box_append(GTK_BOX(display_box), status_label);

  display_label = gtk_label_new("0");
  gtk_widget_add_css_class(display_label, "display");
  gtk_label_set_xalign(GTK_LABEL(display_label), 1);
  gtk_box_append(GTK_BOX(display_box), display_label);

  gtk_box_append(GTK_BOX(main_box), display_frame);

  /* Button definitions - static so they persist */
  static ButtonDef buttons[4][10] = {{{"A", "SL", "LJ"},
                                      {"B", "SR", "ASR"},
                                      {"C", "RL", "RLC"},
                                      {"D", "RR", "RRC"},
                                      {"E", "RLn", NULL},
                                      {"F", "RRn", NULL},
                                      {"7", "MASKL", "#B"},
                                      {"8", "MASKR", "ABS"},
                                      {"9", "RMD", NULL},
                                      {"÷", "XOR", NULL}},
                                     {{"GSB", NULL, "RTN"},
                                      {"GTO", NULL, "LBL"},
                                      {"HEX", "SHOW", NULL},
                                      {"DEC", NULL, NULL},
                                      {"OCT", NULL, "√x"},
                                      {"BIN", NULL, "1/x"},
                                      {"4", "SB", NULL},
                                      {"5", "CB", NULL},
                                      {"6", NULL, NULL},
                                      {"×", "AND", NULL}},
                                     {{"R/S", NULL, "P/R"},
                                      {"SST", NULL, NULL},
                                      {"R↓", NULL, "R↑"},
                                      {"x⇄y", NULL, NULL},
                                      {"BSP", NULL, "CLx"},
                                      {"ENT", NULL, "LSTx"},
                                      {"1", NULL, "x≤y"},
                                      {"2", NULL, "x<0"},
                                      {"3", NULL, "x>y"},
                                      {"-", "NOT", "x>0"}},
                                     {{"ON", NULL, NULL},
                                      {"f", NULL, NULL},
                                      {"g", NULL, NULL},
                                      {"STO", "WSIZE", NULL},
                                      {"RCL", NULL, NULL},
                                      {"0", NULL, "x≠y"},
                                      {".", NULL, "x≠0"},
                                      {"CHS", NULL, "x=y"},
                                      {"+", "OR", "x=0"},
                                      {NULL, NULL, NULL}}};
  /* Fix ENT -> ENTER */
  buttons[2][5].main = "ENTER";

  /* Create button grid */
  for (int row = 0; row < 4; row++) {
    GtkWidget *hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    gtk_widget_set_halign(hbox, GTK_ALIGN_CENTER);

    for (int col = 0; col < 10; col++) {
      if (buttons[row][col].main == NULL)
        break;
      GtkWidget *btn = create_calc_button(&buttons[row][col], provider);
      gtk_box_append(GTK_BOX(hbox), btn);
    }

    gtk_box_append(GTK_BOX(main_box), hbox);
  }

  gtk_window_present(GTK_WINDOW(window));
}

int main(int argc, char **argv) {
  GtkApplication *app =
      gtk_application_new("org.hp16c.calculator", G_APPLICATION_DEFAULT_FLAGS);
  g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
  int status = g_application_run(G_APPLICATION(app), argc, argv);
  g_object_unref(app);
  return status;
}
