#ifndef RISCV_H
#define RISCV_H
#define RISCV_PROJECT_AUTHOR "Richard James Howe"
#define RISCV_PROJECT_LICENSE "0BSD / Public Domain"
#define RISCV_PROJECT_EMAIL "howe.r.j.89@gmail.com"
#define RISCV_PROJECT_REPO "https://github.com/howerj/riscv"
#define RISCV_PROJECT_VERSION "0.0.1"

#include <assert.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>

#ifndef RISCV_API
#define RISCV_API
#endif

typedef uint64_t riscv_reg_t;
typedef int64_t riscv_sreg_t;

struct riscv;
typedef struct riscv riscv_t;

typedef int (*riscv_bus_cb)(riscv_t *rv, uint64_t addr, int width, int store, uint64_t *data);

static inline uint32_t riscv_opcode(riscv_reg_t inst) { return inst & 0x7F; }
static inline uint32_t riscv_rs1(riscv_reg_t inst) { return (inst >> 15) & 0x1F; }
static inline uint32_t riscv_rs2(riscv_reg_t inst) { return (inst >> 20) & 0x1F; }
static inline uint32_t riscv_rd(riscv_reg_t inst) { return (inst >> 7) & 0x1F; }
static inline uint32_t riscv_funct3(riscv_reg_t inst) { return (inst >> 12) & 0x7; }
static inline uint32_t riscv_funct7(riscv_reg_t inst) { return (inst >> 25) & 0x7F; }

static inline riscv_reg_t riscv_i_type(riscv_reg_t i) { return i & 0x80000000 ? 0xFFFFF000 | (i >> 20) : (i >> 20); }

// TODO: Check this, 20 vs 25
static inline riscv_reg_t riscv_s_type(riscv_reg_t i) { const riscv_reg_t t = ((i >> 7) & 0x1F) | ((i >> 20) & 0xFE0); return i & 0x80000000 ? 0xFFFFF000 | t : t; }
static inline riscv_reg_t riscv_u_type(riscv_reg_t i) { return i & 0xFFFFF000; }
// TODO: Check this
static inline riscv_reg_t riscv_b_type(riscv_reg_t i) { const riscv_reg_t t = ((i << 4) & 0x800) | ((i >> 7) & 0x1E) | ((i >> 20) & 0x7E0) | ((i >> 19) & 0x1000); return i & 0x80000000 ? 0xFFFFE000 | t : t; }

// TODO: Check this
static inline riscv_reg_t riscv_j_type(riscv_reg_t i) { const riscv_reg_t t = ((i >> 20) & 0x7FE) | ((i >> 9) & 0x800) | (i & 0xFF000) | ((i >> 11) & 0x100000); return i & 0x80000000 ? 0xFFE00000 | t : t; }

struct riscv {
	riscv_reg_t pc;
	riscv_reg_t regs[32];

	riscv_bus_cb bus;
	void *user;

	int init;
	/*FILE *debug;*/
	/*TODO: always present peripherals (timers/counters, interrupts, memory...) */
};

#ifdef RISCV_IMPLEMENTATION

RISCV_API int riscv_init(riscv_t *rv, riscv_bus_cb bus, void *user, riscv_reg_t reset_vector) {
	assert(rv);
	assert(bus);
	memset(rv, 0, sizeof (*rv));
	rv->bus = bus;
	rv->user = user;
	rv->pc = reset_vector;
	rv->init = 1;
	return 0;
}

// TODO: 64-bit extension instructions, check for 32-bit and 64-bit
// compatibility, implement enough instructions to run Linux
// (see https://stackoverflow.com/questions/48604547/what-is-the-minimum-risc-v-instruction-set-that-runs-gnu-linux)
// These are IMAFD+Zicsr+Zifencei, maybe also C, or RV64GC
RISCV_API int riscv_cycle(riscv_t *rv) {
	assert(rv);
	assert(rv->init);
	riscv_reg_t inst = 0;

	rv->regs[0] = 0;

	int error = rv->bus(rv, rv->pc, 4, 0, &inst);
	if (error) {
		return error;
	}

	const uint32_t opcode = riscv_opcode(inst);
	const uint32_t funct3 = riscv_funct3(inst);
	const uint32_t funct7 = riscv_funct7(inst);
	const uint32_t rs1 = riscv_rs1(inst);
	const uint32_t rs2 = riscv_rs2(inst);
	const uint32_t rd = riscv_rd(inst);

	switch (opcode) {
	case 0x33: /* 011,0011, Arithmetic */
		switch (funct3) {
		case 0x0:
			switch (funct7) {
			case 0x00: rv->regs[rd] = rv->regs[rs1] + rv->regs[rs2]; break; /* add */
			case 0x20: rv->regs[rd] = rv->regs[rs1] - rv->regs[rs2]; break; /* sub */
			}
			break;
		case 0x4: rv->regs[rd] = rv->regs[rs1] ^ rv->regs[rs2]; break; /* xor */
		case 0x6: rv->regs[rd] = rv->regs[rs1] | rv->regs[rs2]; break; /* or  */
		case 0x7: rv->regs[rd] = rv->regs[rs1] & rv->regs[rs2]; break; /* and */
		case 0x1: rv->regs[rd] = rv->regs[rs1] << (rv->regs[rs2] & 0x1F); break; /* sll */
		case 0x5: 
			switch (funct7) {
			case 0x00: rv->regs[rd] = rv->regs[rs1] >> (rv->regs[rs2] & 0x1F); break; /* srl */
			case 0x20: break; // TODO sla
			}
			break;
		case 0x2: rv->regs[rd] = ((riscv_sreg_t)(rv->regs[rs1]) < (riscv_sreg_t)(rv->regs[rs2])) ? 1 : 0; break; /* slt */
		case 0x3: rv->regs[rd] = rv->regs[rs1] < rv->regs[rs2] ? 1 : 0; break; /* sltu */
		}
		
		break;
	case 0x13: /* 001,0011, Arithmetic Immediate*/
		switch (funct3) {
		case 0x0: rv->regs[rd] = rv->regs[rs1] + riscv_i_type(inst); break;
		case 0x4: rv->regs[rd] = rv->regs[rs1] ^ riscv_i_type(inst); break;
		case 0x6: rv->regs[rd] = rv->regs[rs1] | riscv_i_type(inst); break;
		case 0x7: rv->regs[rd] = rv->regs[rs1] & riscv_i_type(inst); break;

		case 0x1: break;
		case 0x5: break;

		case 0x2: rv->regs[rd] = ((riscv_sreg_t)(rv->regs[rs1])) < ((riscv_sreg_t)riscv_i_type(inst)); break;
		case 0x3: rv->regs[rd] = (rv->regs[rs1]) < riscv_i_type(inst); break;
		}
		break;
	case 0x03: /* 000,0011, Load */

		switch (funct3) {
		case 0x0: break;
		case 0x1: break;
		case 0x2: break;
		case 0x4: break;
		case 0x5: break;
		}

		break;
	case 0x23: /* 010,0011, Store */
		break;
	case 0x63: /* 110,0011, Branch */
		break;
	case 0x67: /* 110,1111, Jump and Link */
		break;
	case 0x6F: /* 110,1111, Jump and Link Reg */
		break;
	case 0x73: /* 111,0011, ecall/ebreak */
		break;
	
	default:
		error = -1; /* TODO: Use RISC-V Errors, probably 2 (Illegal Instruction) */
		/*TODO: Add in callback / feature to process unknown instructions */
		break;
	}

	return error;
}

#endif /* RISCV_IMPLEMENTATION */
#endif /* RISCV_H */

