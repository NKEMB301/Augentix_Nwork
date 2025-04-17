#ifndef __AKAE_QR_INCREASE_H__
#define __AKAE_QR_INCREASE_H__

/**
 * akae_qr_increase_get_version - get version
 * return: version string
 */
const char* akae_qr_increase_get_version(void);

/*
 * akae_qr_increase_version - show version
 * return: 0
 */
int akae_qr_increase_version(void);

int akae_vpss_qr_increase_active(int dev, int enable);

#endif // !__AKAE_QR_INCREASE_H__



