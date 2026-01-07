/**
 * HP 16C Programmer's Calculator Clone
 * Engine implementation
 */

#include "engine.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Get word size mask */
static uint64_t get_mask(WordSize ws) {
  switch (ws) {
  case BITS_64:
    return UINT64_MAX;
  case BITS_32:
    return 0xFFFFFFFF;
  case BITS_16:
    return 0xFFFF;
  case BITS_8:
    return 0xFF;
  default:
    return UINT64_MAX;
  }
}

void calc_init(Calculator *calc) {
  memset(calc, 0, sizeof(Calculator));
  calc->base = BASE_DEC;
  calc->word_size = BITS_64;
  calc->signed_mode = true;
  calc->stack_lift_enabled = true;
}

uint64_t calc_mask(Calculator *calc, uint64_t val) {
  return val & get_mask(calc->word_size);
}

void calc_push(Calculator *calc, uint64_t value) {
  calc->status_message[0] = '\0';
  calc->t = calc->z;
  calc->z = calc->y;
  calc->y = calc->x;
  calc->x = calc_mask(calc, value);
  calc->entering_digit = false;
}

uint64_t calc_pop(Calculator *calc) {
  calc->status_message[0] = '\0';
  uint64_t val = calc->x;
  calc->x = calc->y;
  calc->y = calc->z;
  calc->z = calc->t;
  return val;
}

void calc_enter(Calculator *calc) {
  calc->status_message[0] = '\0';
  calc->t = calc->z;
  calc->z = calc->y;
  calc->y = calc->x;
  calc->entering_digit = false;
  calc->stack_lift_enabled = false;
}

void calc_roll_down(Calculator *calc) {
  calc->status_message[0] = '\0';
  uint64_t old_x = calc->x;
  calc->x = calc->y;
  calc->y = calc->z;
  calc->z = calc->t;
  calc->t = old_x;
  calc->entering_digit = false;
}

void calc_roll_up(Calculator *calc) {
  calc->status_message[0] = '\0';
  uint64_t old_t = calc->t;
  calc->t = calc->z;
  calc->z = calc->y;
  calc->y = calc->x;
  calc->x = old_t;
  calc->entering_digit = false;
}

void calc_swap_xy(Calculator *calc) {
  calc->status_message[0] = '\0';
  uint64_t tmp = calc->x;
  calc->x = calc->y;
  calc->y = tmp;
  calc->entering_digit = false;
}

void calc_clear_x(Calculator *calc) {
  calc->status_message[0] = '\0';
  calc->last_x = calc->x;
  calc->x = 0;
  calc->entering_digit = false;
  calc->stack_lift_enabled = false;
}

void calc_append_digit(Calculator *calc, int digit) {
  calc->status_message[0] = '\0';
  if (digit >= (int)calc->base)
    return;

  if (!calc->entering_digit) {
    calc_push(calc, calc->x);
    calc->x = 0;
    calc->entering_digit = true;
  }

  calc->x = calc->x * calc->base + digit;
  calc->x = calc_mask(calc, calc->x);
}

void calc_backspace(Calculator *calc) {
  calc->status_message[0] = '\0';
  if (calc->entering_digit) {
    calc->x /= calc->base;
  }
}

void calc_set_base(Calculator *calc, Base base) {
  calc->status_message[0] = '\0';
  calc->base = base;
  calc->entering_digit = false;
}

void calc_set_word_size(Calculator *calc, WordSize size) {
  calc->word_size = size;
  calc->x = calc_mask(calc, calc->x);
  calc->y = calc_mask(calc, calc->y);
  calc->z = calc_mask(calc, calc->z);
  calc->t = calc_mask(calc, calc->t);
  snprintf(calc->status_message, sizeof(calc->status_message), "%d bit", size);
}

void calc_get_display(Calculator *calc, char *buf, int buf_size) {
  if (calc->status_message[0] != '\0') {
    strncpy(buf, calc->status_message, buf_size);
    return;
  }

  switch (calc->base) {
  case BASE_HEX:
    snprintf(buf, buf_size, "%llX", (unsigned long long)calc->x);
    break;
  case BASE_DEC:
    if (calc->signed_mode) {
      uint64_t msb = 1ULL << (calc->word_size - 1);
      if (calc->x & msb) {
        int64_t neg = (int64_t)calc->x - (1LL << calc->word_size);
        snprintf(buf, buf_size, "%lld", (long long)neg);
        return;
      }
    }
    snprintf(buf, buf_size, "%llu", (unsigned long long)calc->x);
    break;
  case BASE_OCT:
    snprintf(buf, buf_size, "%llo", (unsigned long long)calc->x);
    break;
  case BASE_BIN: {
    char *p = buf;
    int bits = calc->word_size;
    bool started = false;
    for (int i = bits - 1; i >= 0 && p - buf < buf_size - 1; i--) {
      bool bit = (calc->x >> i) & 1;
      if (bit || started || i == 0) {
        *p++ = bit ? '1' : '0';
        started = true;
      }
    }
    *p = '\0';
    break;
  }
  }
}

/* Arithmetic */
void calc_add(Calculator *calc) {
  calc->last_x = calc->x;
  uint64_t result = calc->y + calc->x;
  calc_pop(calc);
  calc->x = calc_mask(calc, result);
  calc->entering_digit = false;
}

void calc_sub(Calculator *calc) {
  calc->last_x = calc->x;
  uint64_t result = calc->y - calc->x;
  calc_pop(calc);
  calc->x = calc_mask(calc, result);
  calc->entering_digit = false;
}

void calc_mul(Calculator *calc) {
  calc->last_x = calc->x;
  uint64_t result = calc->y * calc->x;
  calc_pop(calc);
  calc->x = calc_mask(calc, result);
  calc->entering_digit = false;
}

void calc_div(Calculator *calc) {
  calc->last_x = calc->x;
  if (calc->x == 0) {
    strcpy(calc->status_message, "Error: Div0");
    return;
  }
  uint64_t result = calc->y / calc->x;
  calc_pop(calc);
  calc->x = calc_mask(calc, result);
  calc->entering_digit = false;
}

void calc_chs(Calculator *calc) {
  calc->last_x = calc->x;
  calc->x = calc_mask(calc, (~calc->x) + 1);
  calc->entering_digit = false;
}

void calc_abs(Calculator *calc) {
  calc->last_x = calc->x;
  uint64_t msb = 1ULL << (calc->word_size - 1);
  if (calc->x & msb) {
    calc->x = calc_mask(calc, (~calc->x) + 1);
  }
  calc->entering_digit = false;
}

void calc_remainder(Calculator *calc) {
  calc->last_x = calc->x;
  if (calc->x == 0) {
    strcpy(calc->status_message, "Error: Div0");
    return;
  }
  uint64_t result = calc->y % calc->x;
  calc_pop(calc);
  calc->x = calc_mask(calc, result);
  calc->entering_digit = false;
}

/* Bitwise */
void calc_and(Calculator *calc) {
  calc->last_x = calc->x;
  uint64_t result = calc->y & calc->x;
  calc_pop(calc);
  calc->x = result;
  calc->entering_digit = false;
}

void calc_or(Calculator *calc) {
  calc->last_x = calc->x;
  uint64_t result = calc->y | calc->x;
  calc_pop(calc);
  calc->x = result;
  calc->entering_digit = false;
}

void calc_xor(Calculator *calc) {
  calc->last_x = calc->x;
  uint64_t result = calc->y ^ calc->x;
  calc_pop(calc);
  calc->x = result;
  calc->entering_digit = false;
}

void calc_not(Calculator *calc) {
  calc->last_x = calc->x;
  calc->x = calc_mask(calc, ~calc->x);
  calc->entering_digit = false;
}

/* Shifts */
void calc_shift_left(Calculator *calc) {
  calc->last_x = calc->x;
  calc->x = calc_mask(calc, calc->x << 1);
  calc->entering_digit = false;
}

void calc_shift_right(Calculator *calc) {
  calc->last_x = calc->x;
  calc->x >>= 1;
  calc->entering_digit = false;
}

void calc_rotate_left(Calculator *calc) {
  calc->last_x = calc->x;
  int width = calc->word_size;
  uint64_t msb = (calc->x >> (width - 1)) & 1;
  calc->x = calc_mask(calc, (calc->x << 1) | msb);
  calc->entering_digit = false;
}

void calc_rotate_right(Calculator *calc) {
  calc->last_x = calc->x;
  int width = calc->word_size;
  uint64_t lsb = calc->x & 1;
  calc->x = (calc->x >> 1) | (lsb << (width - 1));
  calc->entering_digit = false;
}

void calc_rotate_left_carry(Calculator *calc) {
  int width = calc->word_size;
  uint64_t msb = (calc->x >> (width - 1)) & 1;
  uint64_t old_carry = calc->carry ? 1 : 0;
  calc->x = calc_mask(calc, (calc->x << 1) | old_carry);
  calc->carry = msb == 1;
  calc->entering_digit = false;
}

void calc_rotate_right_carry(Calculator *calc) {
  int width = calc->word_size;
  uint64_t lsb = calc->x & 1;
  uint64_t old_carry = calc->carry ? (1ULL << (width - 1)) : 0;
  calc->x = (calc->x >> 1) | old_carry;
  calc->carry = lsb == 1;
  calc->entering_digit = false;
}

void calc_asr(Calculator *calc) {
  int width = calc->word_size;
  uint64_t sign_bit = (calc->x >> (width - 1)) & 1;
  calc->x = (calc->x >> 1) | (sign_bit << (width - 1));
  calc->entering_digit = false;
}

/* Bit manipulation */
void calc_set_bit(Calculator *calc, int n) {
  if (n < calc->word_size) {
    calc->x = calc_mask(calc, calc->x | (1ULL << n));
  }
  calc->entering_digit = false;
}

void calc_clear_bit(Calculator *calc, int n) {
  if (n < calc->word_size) {
    calc->x = calc_mask(calc, calc->x & ~(1ULL << n));
  }
  calc->entering_digit = false;
}

bool calc_test_bit(Calculator *calc, int n) {
  if (n < calc->word_size) {
    return ((calc->x >> n) & 1) == 1;
  }
  return false;
}

void calc_count_bits(Calculator *calc) {
  int count = 0;
  uint64_t v = calc->x;
  while (v) {
    count += v & 1;
    v >>= 1;
  }
  calc_push(calc, count);
}

void calc_mask_left(Calculator *calc) {
  int n = (int)calc->x;
  int width = calc->word_size;
  uint64_t result;
  if (n >= width) {
    result = get_mask(calc->word_size);
  } else if (n == 0) {
    result = 0;
  } else {
    result = ((1ULL << n) - 1) << (width - n);
  }
  calc->x = calc_mask(calc, result);
  calc->entering_digit = false;
}

void calc_mask_right(Calculator *calc) {
  int n = (int)calc->x;
  int width = calc->word_size;
  uint64_t result;
  if (n >= width) {
    result = get_mask(calc->word_size);
  } else if (n == 0) {
    result = 0;
  } else {
    result = (1ULL << n) - 1;
  }
  calc->x = calc_mask(calc, result);
  calc->entering_digit = false;
}

/* Memory */
void calc_sto(Calculator *calc, int index) {
  if (index < 32) {
    calc->memory[index] = calc->x;
    calc->entering_digit = false;
  }
}

void calc_rcl(Calculator *calc, int index) {
  if (index < 32) {
    calc_push(calc, calc->memory[index]);
  }
}

void calc_rcl_last_x(Calculator *calc) { calc_push(calc, calc->last_x); }

/* Conditionals */
bool calc_x_eq_0(Calculator *calc) { return calc->x == 0; }
bool calc_x_neq_0(Calculator *calc) { return calc->x != 0; }
bool calc_x_lt_0(Calculator *calc) {
  uint64_t msb = 1ULL << (calc->word_size - 1);
  return (calc->x & msb) != 0;
}
bool calc_x_gt_0(Calculator *calc) {
  uint64_t msb = 1ULL << (calc->word_size - 1);
  return calc->x != 0 && (calc->x & msb) == 0;
}
bool calc_x_eq_y(Calculator *calc) { return calc->x == calc->y; }
bool calc_x_neq_y(Calculator *calc) { return calc->x != calc->y; }
bool calc_x_lte_y(Calculator *calc) { return calc->x <= calc->y; }
bool calc_x_gt_y(Calculator *calc) { return calc->x > calc->y; }

/* Programming */
void calc_toggle_prgm(Calculator *calc) {
  calc->prgm_mode = !calc->prgm_mode;
  strcpy(calc->status_message, calc->prgm_mode ? "PRGM" : "RUN");
}

void calc_record_instruction(Calculator *calc, const char *op, int operand,
                             bool has_op) {
  if (!calc->prgm_mode || calc->program_len >= 203)
    return;

  Instruction *instr = &calc->program[calc->program_len];
  strncpy(instr->op_name, op, sizeof(instr->op_name) - 1);
  instr->op_name[sizeof(instr->op_name) - 1] = '\0';
  instr->operand = operand;
  instr->has_operand = has_op;
  calc->program_len++;
  calc->pc = calc->program_len;
}

void calc_run_program(Calculator *calc) {
  calc->pc = 0;
  calc->running = true;
  calc->status_message[0] = '\0';

  if (calc->program_len == 0) {
    strcpy(calc->status_message, "No Program");
    calc->running = false;
    return;
  }

  int steps = 0;
  while (calc->running && steps < 100000) {
    if (calc->pc >= calc->program_len) {
      calc->running = false;
      break;
    }
    calc_step_program(calc);
    steps++;
  }

  if (steps >= 100000) {
    strcpy(calc->status_message, "Error: Timeout");
    calc->running = false;
  }
}

void calc_step_program(Calculator *calc) {
  if (calc->pc >= calc->program_len) {
    calc->running = false;
    return;
  }

  if (calc->skip_next) {
    calc->skip_next = false;
    calc->pc++;
    return;
  }

  Instruction *instr = &calc->program[calc->pc];
  calc->pc++;
  calc_dispatch(calc, instr);
}

void calc_dispatch(Calculator *calc, Instruction *instr) {
  const char *op = instr->op_name;
  int arg = instr->operand;

  if (strcmp(op, "+") == 0)
    calc_add(calc);
  else if (strcmp(op, "-") == 0)
    calc_sub(calc);
  else if (strcmp(op, "*") == 0 || strcmp(op, "×") == 0)
    calc_mul(calc);
  else if (strcmp(op, "/") == 0 || strcmp(op, "÷") == 0)
    calc_div(calc);
  else if (strcmp(op, "CHS") == 0)
    calc_chs(calc);
  else if (strcmp(op, "ABS") == 0)
    calc_abs(calc);
  else if (strcmp(op, "RMD") == 0)
    calc_remainder(calc);
  else if (strcmp(op, "AND") == 0)
    calc_and(calc);
  else if (strcmp(op, "OR") == 0)
    calc_or(calc);
  else if (strcmp(op, "XOR") == 0)
    calc_xor(calc);
  else if (strcmp(op, "NOT") == 0)
    calc_not(calc);
  else if (strcmp(op, "SL") == 0)
    calc_shift_left(calc);
  else if (strcmp(op, "SR") == 0)
    calc_shift_right(calc);
  else if (strcmp(op, "RL") == 0)
    calc_rotate_left(calc);
  else if (strcmp(op, "RR") == 0)
    calc_rotate_right(calc);
  else if (strcmp(op, "RLC") == 0)
    calc_rotate_left_carry(calc);
  else if (strcmp(op, "RRC") == 0)
    calc_rotate_right_carry(calc);
  else if (strcmp(op, "ASR") == 0)
    calc_asr(calc);
  else if (strcmp(op, "#B") == 0)
    calc_count_bits(calc);
  else if (strcmp(op, "MASKL") == 0)
    calc_mask_left(calc);
  else if (strcmp(op, "MASKR") == 0)
    calc_mask_right(calc);
  else if (strcmp(op, "ENTER") == 0)
    calc_enter(calc);
  else if (strcmp(op, "R↓") == 0)
    calc_roll_down(calc);
  else if (strcmp(op, "R↑") == 0)
    calc_roll_up(calc);
  else if (strcmp(op, "x⇄y") == 0)
    calc_swap_xy(calc);
  else if (strcmp(op, "CLx") == 0)
    calc_clear_x(calc);
  else if (strcmp(op, "LSTx") == 0)
    calc_rcl_last_x(calc);
  else if (strcmp(op, "STO") == 0 && instr->has_operand)
    calc_sto(calc, arg);
  else if (strcmp(op, "RCL") == 0 && instr->has_operand)
    calc_rcl(calc, arg);
  else if (strcmp(op, "SB") == 0 && instr->has_operand)
    calc_set_bit(calc, arg);
  else if (strcmp(op, "CB") == 0 && instr->has_operand)
    calc_clear_bit(calc, arg);
  else if (strcmp(op, "GTO") == 0 && instr->has_operand) {
    if (arg < calc->program_len)
      calc->pc = arg;
  } else if (strcmp(op, "RTN") == 0) {
    if (calc->return_sp > 0) {
      calc->pc = calc->return_stack[--calc->return_sp];
    } else {
      calc->running = false;
    }
  } else if (strcmp(op, "x=0") == 0) {
    if (!calc_x_eq_0(calc))
      calc->skip_next = true;
  } else if (strcmp(op, "x≠0") == 0) {
    if (!calc_x_neq_0(calc))
      calc->skip_next = true;
  } else if (strcmp(op, "x<0") == 0) {
    if (!calc_x_lt_0(calc))
      calc->skip_next = true;
  } else if (strcmp(op, "x>0") == 0) {
    if (!calc_x_gt_0(calc))
      calc->skip_next = true;
  } else if (strcmp(op, "x=y") == 0) {
    if (!calc_x_eq_y(calc))
      calc->skip_next = true;
  } else if (strcmp(op, "x≠y") == 0) {
    if (!calc_x_neq_y(calc))
      calc->skip_next = true;
  } else if (strcmp(op, "x≤y") == 0) {
    if (!calc_x_lte_y(calc))
      calc->skip_next = true;
  } else if (strcmp(op, "x>y") == 0) {
    if (!calc_x_gt_y(calc))
      calc->skip_next = true;
  } else if (strlen(op) == 1 && op[0] >= '0' && op[0] <= '9') {
    calc_append_digit(calc, op[0] - '0');
  } else if (strlen(op) == 1 && op[0] >= 'A' && op[0] <= 'F') {
    calc_append_digit(calc, op[0] - 'A' + 10);
  }
}
