/**
 * @file    regs/spi_regs.h
 * @brief   SPI register layout, instances and bit positions.
 *
 * Layer: DEVICE (controller registers only, no logic).
 */

#ifndef SPI_REGS_H_
#define SPI_REGS_H_

#include <stdint.h>
#include <stddef.h>
#include "stm32f407xx_memmap.h"
#include "drv_compiler.h"
#include "Std_Types.h"

#ifndef REG_IO
#define REG_IO volatile              /**< Qualifier for memory-mapped registers */
#endif

/** @brief SPI registers. */
typedef struct
{
    REG_IO uint32_t CR1;     /**< 0x00 */
    REG_IO uint32_t CR2;     /**< 0x04 */
    REG_IO uint32_t SR;      /**< 0x08 */
    REG_IO uint32_t DR;      /**< 0x0C */
    REG_IO uint32_t CRCPR;   /**< 0x10 */
    REG_IO uint32_t RXCRCR;  /**< 0x14 */
    REG_IO uint32_t TXCRCR;  /**< 0x18 */
    REG_IO uint32_t I2SCFGR; /**< 0x1C */
    REG_IO uint32_t I2SPR;   /**< 0x20 */
} SPI_RegDef_t;

DRV_STATIC_ASSERT(offsetof(SPI_RegDef_t, I2SPR) == 0x20U, "SPI layout");

#define SPI1         ((SPI_RegDef_t *)SPI1_BASEADDR)
#define SPI2         ((SPI_RegDef_t *)SPI2_BASEADDR)
#define SPI3         ((SPI_RegDef_t *)SPI3_BASEADDR)

/** @name SPI_CR1 */
/**@{*/
#define SPI_CR1_CPHA      (0U)
#define SPI_CR1_CPOL      (1U)
#define SPI_CR1_MSTR      (2U)
#define SPI_CR1_BR        (3U)
#define SPI_CR1_SPE       (6U)
#define SPI_CR1_LSBFIRST  (7U)
#define SPI_CR1_SSI       (8U)
#define SPI_CR1_SSM       (9U)
#define SPI_CR1_RXONLY    (10U)
#define SPI_CR1_DFF       (11U)
#define SPI_CR1_CRCNEXT   (12U)
#define SPI_CR1_CRCEN     (13U)
#define SPI_CR1_BIDIOE    (14U)
#define SPI_CR1_BIDIMODE  (15U)
/**@}*/

/** @name SPI_CR2 */
/**@{*/
#define SPI_CR2_RXDMAEN  (0U)
#define SPI_CR2_TXDMAEN  (1U)
#define SPI_CR2_SSOE     (2U)
#define SPI_CR2_FRF      (4U)
#define SPI_CR2_ERRIE    (5U)
#define SPI_CR2_RXNEIE   (6U)
#define SPI_CR2_TXEIE    (7U)
/**@}*/

/** @name SPI_SR */
/**@{*/
#define SPI_SR_RXNE    (0U)
#define SPI_SR_TXE     (1U)
#define SPI_SR_CHSIDE  (2U)
#define SPI_SR_UDR     (3U)
#define SPI_SR_CRCERR  (4U)
#define SPI_SR_MODF    (5U)
#define SPI_SR_OVR     (6U)
#define SPI_SR_BSY     (7U)
#define SPI_SR_FRE     (8U)
/**@}*/

#endif /* SPI_REGS_H_ */
