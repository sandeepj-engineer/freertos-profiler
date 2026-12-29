/**
 * @file    regs/i2c_regs.h
 * @brief   I2C register layout, instances and bit positions.
 *
 * Layer: DEVICE (controller registers only, no logic).
 */

#ifndef I2C_REGS_H_
#define I2C_REGS_H_

#include <stdint.h>
#include <stddef.h>
#include "stm32f407xx_memmap.h"
#include "drv_compiler.h"
#include "Std_Types.h"

#ifndef REG_IO
#define REG_IO volatile              /**< Qualifier for memory-mapped registers */
#endif

/** @brief I2C registers. */
typedef struct
{
    REG_IO uint32_t CR1;     /**< 0x00 */
    REG_IO uint32_t CR2;     /**< 0x04 */
    REG_IO uint32_t OAR1;    /**< 0x08 */
    REG_IO uint32_t OAR2;    /**< 0x0C */
    REG_IO uint32_t DR;      /**< 0x10 */
    REG_IO uint32_t SR1;     /**< 0x14 */
    REG_IO uint32_t SR2;     /**< 0x18 */
    REG_IO uint32_t CCR;     /**< 0x1C */
    REG_IO uint32_t TRISE;   /**< 0x20 */
    REG_IO uint32_t FLTR;    /**< 0x24 */
} I2C_RegDef_t;

DRV_STATIC_ASSERT(offsetof(I2C_RegDef_t, FLTR) == 0x24U, "I2C layout");

#define I2C1         ((I2C_RegDef_t *)I2C1_BASEADDR)
#define I2C2         ((I2C_RegDef_t *)I2C2_BASEADDR)
#define I2C3         ((I2C_RegDef_t *)I2C3_BASEADDR)

/** @name I2C_CR1 */
/**@{*/
#define I2C_CR1_PE         (0U)
#define I2C_CR1_SMBUS      (1U)
#define I2C_CR1_SMBTYPE    (3U)
#define I2C_CR1_ENARP      (4U)
#define I2C_CR1_ENPEC      (5U)
#define I2C_CR1_ENGC       (6U)
#define I2C_CR1_NOSTRETCH  (7U)
#define I2C_CR1_START      (8U)
#define I2C_CR1_STOP       (9U)
#define I2C_CR1_ACK        (10U)
#define I2C_CR1_POS        (11U)
#define I2C_CR1_PEC        (12U)
#define I2C_CR1_ALERT      (13U)
#define I2C_CR1_SWRST      (15U)
/**@}*/

/** @name I2C_OAR1 */
/**@{*/
#define I2C_OAR1_ADD0     (0U)
#define I2C_OAR1_ADD      (1U)
#define I2C_OAR1_ADDMODE  (15U)
/**@}*/

/** @name I2C_OAR2 */
/**@{*/
#define I2C_OAR2_ENDUAL  (0U)
#define I2C_OAR2_ADD2    (1U)
/**@}*/

/** @name I2C_CR2 */
/**@{*/
#define I2C_CR2_FREQ     (0U)
#define I2C_CR2_ITERREN  (8U)
#define I2C_CR2_ITEVTEN  (9U)
#define I2C_CR2_ITBUFEN  (10U)
#define I2C_CR2_DMAEN    (11U)
#define I2C_CR2_LAST     (12U)
/**@}*/

/** @name I2C_SR1 */
/**@{*/
#define I2C_SR1_SB        (0U)
#define I2C_SR1_ADDR      (1U)
#define I2C_SR1_BTF       (2U)
#define I2C_SR1_ADD10     (3U)
#define I2C_SR1_STOPF     (4U)
#define I2C_SR1_RxNE      (6U)
#define I2C_SR1_TxE       (7U)
#define I2C_SR1_BERR      (8U)
#define I2C_SR1_ARLO      (9U)
#define I2C_SR1_AF        (10U)
#define I2C_SR1_OVR       (11U)
#define I2C_SR1_PECERR    (12U)
#define I2C_SR1_TIMEOUT   (14U)
#define I2C_SR1_SMBALERT  (15U)
/**@}*/

/** @name I2C_SR2 */
/**@{*/
#define I2C_SR2_MSL         (0U)
#define I2C_SR2_BUSY        (1U)
#define I2C_SR2_TRA         (2U)
#define I2C_SR2_GENCALL     (4U)
#define I2C_SR2_SMBDEFAULT  (5U)
#define I2C_SR2_SMBHOST     (6U)
#define I2C_SR2_DUALF       (7U)
#define I2C_SR2_PEC         (8U)
/**@}*/

/** @name I2C_CCR */
/**@{*/
#define I2C_CCR_CCR   (0U)
#define I2C_CCR_DUTY  (14U)
#define I2C_CCR_FS    (15U)
/**@}*/

/** @name I2C_TRISE */
/**@{*/
#define I2C_TRISE_TRISE  (0U)
/**@}*/

/** @name I2C_FLTR */
/**@{*/
#define I2C_FLTR_DNF    (0U)
#define I2C_FLTR_ANOFF  (4U)
/**@}*/

#endif /* I2C_REGS_H_ */
