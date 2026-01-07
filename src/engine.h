/**
 * HP 16C Programmer's Calculator Clone
 * Engine - RPN stack and calculator state
 */

#ifndef ENGINE_H
#define ENGINE_H

#include <stdint.h>
#include <stdbool.h>

/* Number base */
typedef enum {
    BASE_HEX = 16,
    BASE_DEC = 10,
    BASE_OCT = 8,
    BASE_BIN = 2
} Base;

/* Word size */
typedef enum {
    BITS_64 = 64,
    BITS_32 = 32,
    BITS_16 = 16,
    BITS_8 = 8
} WordSize;

/* Instruction for programming mode */
typedef struct {
    char op_name[16];
    int operand;
    bool has_operand;
} Instruction;

/* Main calculator engine */
typedef struct {
    /* RPN Stack */
    uint64_t x, y, z, t;
    uint64_t last_x;
    
    /* Modes */
    Base base;
    WordSize word_size;
    bool signed_mode;
    
    /* State */
    bool carry;
    bool entering_digit;
    bool stack_lift_enabled;
    char status_message[64];
    
    /* Memory */
    uint64_t memory[32];
    bool flags[10];
    
    /* Programming */
    bool prgm_mode;
    Instruction program[203];
    int program_len;
    int pc;
    int return_stack[4];
    int return_sp;
    bool skip_next;
    bool running;
} Calculator;

/* Initialize calculator */
void calc_init(Calculator *calc);

/* Mask value to word size */
uint64_t calc_mask(Calculator *calc, uint64_t val);

/* Stack operations */
void calc_push(Calculator *calc, uint64_t value);
uint64_t calc_pop(Calculator *calc);
void calc_enter(Calculator *calc);
void calc_roll_down(Calculator *calc);
void calc_roll_up(Calculator *calc);
void calc_swap_xy(Calculator *calc);
void calc_clear_x(Calculator *calc);

/* Digit entry */
void calc_append_digit(Calculator *calc, int digit);
void calc_backspace(Calculator *calc);

/* Base and word size */
void calc_set_base(Calculator *calc, Base base);
void calc_set_word_size(Calculator *calc, WordSize size);

/* Get display string */
void calc_get_display(Calculator *calc, char *buf, int buf_size);

/* Arithmetic */
void calc_add(Calculator *calc);
void calc_sub(Calculator *calc);
void calc_mul(Calculator *calc);
void calc_div(Calculator *calc);
void calc_chs(Calculator *calc);
void calc_abs(Calculator *calc);
void calc_remainder(Calculator *calc);

/* Bitwise */
void calc_and(Calculator *calc);
void calc_or(Calculator *calc);
void calc_xor(Calculator *calc);
void calc_not(Calculator *calc);

/* Shifts */
void calc_shift_left(Calculator *calc);
void calc_shift_right(Calculator *calc);
void calc_rotate_left(Calculator *calc);
void calc_rotate_right(Calculator *calc);
void calc_rotate_left_carry(Calculator *calc);
void calc_rotate_right_carry(Calculator *calc);
void calc_asr(Calculator *calc);

/* Bit manipulation */
void calc_set_bit(Calculator *calc, int n);
void calc_clear_bit(Calculator *calc, int n);
bool calc_test_bit(Calculator *calc, int n);
void calc_count_bits(Calculator *calc);
void calc_mask_left(Calculator *calc);
void calc_mask_right(Calculator *calc);

/* Memory */
void calc_sto(Calculator *calc, int index);
void calc_rcl(Calculator *calc, int index);
void calc_rcl_last_x(Calculator *calc);

/* Conditionals */
bool calc_x_eq_0(Calculator *calc);
bool calc_x_neq_0(Calculator *calc);
bool calc_x_lt_0(Calculator *calc);
bool calc_x_gt_0(Calculator *calc);
bool calc_x_eq_y(Calculator *calc);
bool calc_x_neq_y(Calculator *calc);
bool calc_x_lte_y(Calculator *calc);
bool calc_x_gt_y(Calculator *calc);

/* Programming */
void calc_toggle_prgm(Calculator *calc);
void calc_record_instruction(Calculator *calc, const char *op, int operand, bool has_op);
void calc_run_program(Calculator *calc);
void calc_step_program(Calculator *calc);
void calc_dispatch(Calculator *calc, Instruction *instr);

#endif /* ENGINE_H */
