

#ifndef SE_DEVTYPES_H_
#define SE_DEVTYPES_H_

/** \defgroup device SEDevice (se_)
   @{ */

#ifdef __cplusplus
extern "C" {
#endif

/** \brief The supported Device type in Secure Element library */
typedef enum
{
    SQ7131   = 0,
    SE_DEV_UNKNOWN = 0x7E,
    SE_DEV_INVALID = 0x7F,
} SEDeviceType;

#ifdef __cplusplus
}
#endif
/** @} */
#endif /* SE_DEVTYPES_H_ */
