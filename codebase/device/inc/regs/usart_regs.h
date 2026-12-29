/**
 * @file    regs/usart_regs.h
 * @brief   USART/UART register layout, instances and bit positions.
 *
 * Layer: DEVICE (controller registers only, no logic).
 */

#ifndef USART_REGS_H_
#define USART_REGS_H_

#include <stdint.h>
#include <stddef.h>
#include "stm32f407xx_memmap.h"
#include "drv_compiler.h"
#include "Std_Types.h"

#ifndef REG_IO
#define REG_IO volatile              /**< Qualifier for memory-mapped registers */
#endif

/** @brief USART / UART registers. */
typedef struct
{
    REG_IO uint32_t SR;      /**< 0x00 */
    REG_IO uint32_t DR;      /**< 0x04 */
    REG_IO uint32_t BRR;     /**< 0x08 */
    REG_IO uint32_t CR1;     /**< 0x0C */
    REG_IO uint32_t CR2;     /**< 0x10 */
    REG_IO uint32_t CR3;     /**< 0x14 */
    REG_IO uint32_t GTPR;    /**< 0x18 */
} USART_RegDef_t;

DRV_STATIC_ASSERT(offsetof(USART_RegDef_t, GTPR) == 0x18U, "USART layout");

#define USART1       ((USART_RegDef_t *)USART1_BASEADDR)
#define USART2       ((USART_RegDef_t *)USART2_BASEADDR)
#define USART3       ((USART_RegDef_t *)USART3_BASEADDR)
#define UART4        ((USART_RegDef_t *)UART4_BASEADDR)
#define UART5        ((USART_RegDef_t *)UART5_BASEADDR)
#define USART6       ((USART_RegDef_t *)USART6_BASEADDR)

/** @name USART_SR */
/**@{*/
#define USART_SR_PE    (0U)
#define USART_SR_FE    (1U)
#define USART_SR_NF    (2U)
#define USART_SR_ORE   (3U)
#define USART_SR_IDLE  (4U)
#define USART_SR_RXNE  (5U)
#define USART_SR_TC    (6U)
#define USART_SR_TXE   (7U)
#define USART_SR_LBD   (8U)
#define USART_SR_CTS   (9U)
/**@}*/

/** @name USART_DR */
/**@{*/
#define USART_DR_DR  (0U)
/**@}*/

/** @name USART_BRR */
/**@{*/
#define USART_BRR_DIV_FRACTION  (0U)
#define USART_BRR_DIV_MANTISSA  (4U)
/**@}*/

/** @name USART_CR1 */
/**@{*/
#define USART_CR1_SBK     (0U)
#define USART_CR1_RWU     (1U)
#define USART_CR1_RE      (2U)
#define USART_CR1_TE      (3U)
#define USART_CR1_IDLEIE  (4U)
#define USART_CR1_RXNEIE  (5U)
#define USART_CR1_TCIE    (6U)
#define USART_CR1_TXEIE   (7U)
#define USART_CR1_PEIE    (8U)
#define USART_CR1_PS      (9U)
#define USART_CR1_PCE     (10U)
#define USART_CR1_WAKE    (11U)
#define USART_CR1_M       (12U)
#define USART_CR1_UE      (13U)
#define USART_CR1_OVER8   (15U)
/**@}*/

/** @name USART_CR2 (ADD is bits 3:0) */
/**@{*/
#define USART_CR2_ADD    (0U)
#define USART_CR2_LBDL   (5U)
#define USART_CR2_LBDIE  (6U)
#define USART_CR2_LBCL   (8U)
#define USART_CR2_CPHA   (9U)
#define USART_CR2_CPOL   (10U)
#define USART_CR2_CLKEN  (11U)
#define USART_CR2_STOP   (12U)
#define USART_CR2_LINEN  (14U)
/**@}*/

/** @name USART_CR3 */
/**@{*/
#define USART_CR3_EIE     (0U)
#define USART_CR3_IREN    (1U)
#define USART_CR3_IRLP    (2U)
#define USART_CR3_HDSEL   (3U)
#define USART_CR3_NACK    (4U)
#define USART_CR3_SCEN    (5U)
#define USART_CR3_DMAR    (6U)
#define USART_CR3_DMAT    (7U)
#define USART_CR3_RTSE    (8U)
#define USART_CR3_CTSE    (9U)
#define USART_CR3_CTSIE   (10U)
#define USART_CR3_ONEBIT  (11U)
/**@}*/

/** @name USART_GTPR */
/**@{*/
#define USART_GTPR_PSC  (0U)
#define USART_GTPR_GT   (8U)
/**@}*/

#endif /* USART_REGS_H_ */
