
#ifndef __NK_AUDIO_CODEC_H_
#define __NK_AUDIO_CODEC_H_

#ifdef __cplusplus
extern "C" {
#endif

///* Audio Codec */
typedef enum __AUDIO_ENC_TYPE
{
	NK_AUDIO_ENC_G711A    =	0,      /**< G711 A law */
	NK_AUDIO_ENC_G711U    =	1,      /**< G711 U law */
	NK_AUDIO_ENC_PCM      =	2,      /**< PCM */
	NK_AUDIO_ENC_Cnt
}NK_AUDIO_TYPE_E;

typedef struct
{
	unsigned int  ucAudioCodec;         /// NK_AUDIO_TYPE_E
	unsigned int  ucAudioChannel;       /// 1 2
	unsigned int  u32AudioSamplerate;   /// 8000
	unsigned int  u32PCMBitSize;        /// 16
	unsigned int  inputSamples;         /// 1024(1024*ucAudioChannel)
	unsigned int  maxOutputBytes;       /// 8192
	void *pcm_ringbuf;
}NK_ENC_INFO_S;

/**
 * @brief 
 * @param pEncInfo 
 * @return : NK_AAC_EncodeFrame 
 *         :NULL
 **/
void *NK_AAC_EncodeInit(NK_ENC_INFO_S *pEncInfo);

/**
 * @brief 
 * @param handle 
 * @return  1 : 
 *          0 : 
 **/
int NK_AAC_EncodeDeinit(void *handle, NK_ENC_INFO_S *pEncInfo);

/**
 * @brief aacaacBuffer
 * @param handle, 
 * @param srcBuffer, init
 * @param srcBufferSize, 
 * @param aacBuffer, aac,  8192(initmaxOutputBytes)
 * @param aacBufferSize 
 * @return < 0 : 
           > 0 : 
             0 : 
 **/
int NK_AAC_EncodeFrame(void *handle, NK_ENC_INFO_S *pEncInfo,
	unsigned char *srcBuffer, unsigned int srcBufferSize, 
	unsigned char *aacBuffer, unsigned int *aacBufferSize);

/**
 * @brief 
 * @param 
 * @return : NK_G711ToAAC_Encode 
 *         :NULL
 **/
void * NK_AAC_DecodeInit();

/**
 * @brief AAC
 * @param handle, 
 * @param pIndata, 
 * @param inSize, 
 * @return <0 : 
 *         >0 : 
 *         =0 :       
 **/
int NK_AAC_DecodeFillFrames(void *handle, unsigned char *pIndata, unsigned int inSize);

/**
 * @brief PCM1AAC2048
 * @param handle, 
 * @param pOutBuff, PCM
 * @param outBuffSize, PCM
 * @return <0 : 
 *         >0 : 
 *         =0 : 
 **/
int NK_AAC_DecodeGetFrame(void *handle, unsigned char *pOutBuff, unsigned int outBuffSize);

/**
 * @brief 
 * @param handle 
 * @return 0: :
 */
int NK_AAC_DecodeEnd(void *handle);

/**
 * @brief 
 * @param handle 
 * @return  1 : 
 *          0 : 
 **/
int NK_AAC_DecodeDeinit(void *handle);




void * NK_MP3_EncodeInit(NK_ENC_INFO_S *pEncInfo);
int NK_MP3_EncodeFrame(void *handle, NK_ENC_INFO_S *pEncInfo, 
	unsigned char *srcBuffer, unsigned int srcBufferSize, 
	unsigned char *mp3Buffer, unsigned int *mp3BufferSize);
int NK_MP3_EncodeDeinit(void *handle, NK_ENC_INFO_S *pEncInfo);

void * NK_MP3_DecodeInit();

int NK_MP3_DecodeGetFrame(void *handle, unsigned char *pOutBuff, unsigned int outBuffSize);

int NK_MP3_DecodeFillFrames(void *handle, unsigned char *pIndata, unsigned int inSize);

int NK_MP3_DecodeDeinit(void *handle);


#ifdef __cplusplus
}
#endif

#endif
