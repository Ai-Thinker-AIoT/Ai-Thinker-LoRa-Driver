/* GCC implementations for legacy CMSIS core_cm3.h extern intrinsics. */
#if defined(__GNUC__) && (defined(__arm__) || defined(__thumb__))
#include <stdint.h>

uint32_t __get_PSP(void) { uint32_t r; __asm volatile ("mrs %0, psp" : "=r" (r)); return r; }
void __set_PSP(uint32_t v) { __asm volatile ("msr psp, %0" : : "r" (v) : "memory"); }
uint32_t __get_MSP(void) { uint32_t r; __asm volatile ("mrs %0, msp" : "=r" (r)); return r; }
void __set_MSP(uint32_t v) { __asm volatile ("msr msp, %0" : : "r" (v) : "memory"); }
uint32_t __get_BASEPRI(void) { uint32_t r; __asm volatile ("mrs %0, basepri" : "=r" (r)); return r; }
void __set_BASEPRI(uint32_t v) { __asm volatile ("msr basepri, %0" : : "r" (v) : "memory"); }
uint32_t __get_PRIMASK(void) { uint32_t r; __asm volatile ("mrs %0, primask" : "=r" (r)); return r; }
void __set_PRIMASK(uint32_t v) { __asm volatile ("msr primask, %0" : : "r" (v) : "memory"); }
uint32_t __get_FAULTMASK(void) { uint32_t r; __asm volatile ("mrs %0, faultmask" : "=r" (r)); return r; }
void __set_FAULTMASK(uint32_t v) { __asm volatile ("msr faultmask, %0" : : "r" (v) : "memory"); }
uint32_t __get_CONTROL(void) { uint32_t r; __asm volatile ("mrs %0, control" : "=r" (r)); return r; }
void __set_CONTROL(uint32_t v) { __asm volatile ("msr control, %0" : : "r" (v) : "memory"); }
uint32_t __REV(uint32_t v) { uint32_t r; __asm volatile ("rev %0, %1" : "=r" (r) : "r" (v)); return r; }
uint32_t __REV16(uint16_t v) { uint32_t r; __asm volatile ("rev16 %0, %1" : "=r" (r) : "r" ((uint32_t)v)); return r; }
int32_t __REVSH(int16_t v) { int32_t r; __asm volatile ("revsh %0, %1" : "=r" (r) : "r" (v)); return r; }
uint32_t __RBIT(uint32_t v) { uint32_t r; __asm volatile ("rbit %0, %1" : "=r" (r) : "r" (v)); return r; }
uint8_t __LDREXB(uint8_t *p) { uint32_t r; __asm volatile ("ldrexb %0, [%1]" : "=r" (r) : "r" (p) : "memory"); return (uint8_t)r; }
uint16_t __LDREXH(uint16_t *p) { uint32_t r; __asm volatile ("ldrexh %0, [%1]" : "=r" (r) : "r" (p) : "memory"); return (uint16_t)r; }
uint32_t __LDREXW(uint32_t *p) { uint32_t r; __asm volatile ("ldrex %0, [%1]" : "=r" (r) : "r" (p) : "memory"); return r; }
uint32_t __STREXB(uint8_t v, uint8_t *p) { uint32_t r; __asm volatile ("strexb %0, %1, [%2]" : "=&r" (r) : "r" ((uint32_t)v), "r" (p) : "memory"); return r; }
uint32_t __STREXH(uint16_t v, uint16_t *p) { uint32_t r; __asm volatile ("strexh %0, %1, [%2]" : "=&r" (r) : "r" ((uint32_t)v), "r" (p) : "memory"); return r; }
uint32_t __STREXW(uint32_t v, uint32_t *p) { uint32_t r; __asm volatile ("strex %0, %1, [%2]" : "=&r" (r) : "r" (v), "r" (p) : "memory"); return r; }
#endif
