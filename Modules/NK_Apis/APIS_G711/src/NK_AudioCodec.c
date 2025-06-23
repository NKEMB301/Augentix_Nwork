#include <stdio.h>
#include <string.h>
#include "APIS_G711/NK_AudioCodec.h"
#define SUPPORT_AUDIO_AAC

#ifdef SUPPORT_AUDIO_AAC
#include "fdk-aac/aacenc_lib.h"
#include "fdk-aac/aacdecoder_lib.h"
#include "APIS_G711/APIS_G711.h"
#include "APIS_RingBuffer/ringbuf.h"
#include "APIS_Log/APIS_Log.h"

#define PCM_RINGBUF_SIZE                (1024 * 20)
#define MAX_PCM_READ                    (1024 * 2)

void * NK_AAC_EncodeInit(NK_ENC_INFO_S *pEncInfo)
{
	unsigned long inputSamples = 0, maxOutputBytes = 0;

	if(NULL == pEncInfo){
		NK_ERROR("pEncInfo is NULL!\n");
		return NULL;
	}

	if(pEncInfo->ucAudioCodec >= NK_AUDIO_ENC_Cnt)
	{
		NK_ERROR("Unsupported ucAudioCodec(%d) > %d\n", pEncInfo->ucAudioCodec, NK_AUDIO_ENC_Cnt);
		return NULL;
	}

	if(pEncInfo->ucAudioChannel > 2) //Faac2
	{
		NK_ERROR("Unsupported ucAudioChannel(%d)! max is 2\n", pEncInfo->ucAudioChannel);
		return NULL;
	}

	if(pEncInfo->u32PCMBitSize != 16) //16bit
	{
		NK_ERROR("Unsupported u32PCMBitSize(%d)! only support 16bit\n", pEncInfo->u32PCMBitSize);
		return NULL;
	}

	//ringbuf
	if(pEncInfo->pcm_ringbuf == NULL)
	{
		pEncInfo->pcm_ringbuf = nk_ringbuf_new(PCM_RINGBUF_SIZE);
		if(pEncInfo->pcm_ringbuf == NULL)
		{
			goto FAILED;;
		}
	}

	HANDLE_AACENCODER handle;
	AACENC_InfoStruct aacInfo;
	CHANNEL_MODE mode;
	int aot = 2; //lc 

	switch (pEncInfo->ucAudioChannel) {
		case 1: mode = MODE_1;       break;
		case 2: mode = MODE_2;       break;
		case 3: mode = MODE_1_2;     break;
		case 4: mode = MODE_1_2_1;   break;
		case 5: mode = MODE_1_2_2;   break;
		case 6: mode = MODE_1_2_2_1; break;
		default:
			NK_ERROR( "Unsupported WAV channels %d\n", pEncInfo->ucAudioChannel);
			return NULL;
	}

	//aac 
	if (aacEncOpen(&handle, 1, pEncInfo->ucAudioChannel) != AACENC_OK) {
		NK_ERROR( "Unable to open encoder\n");
		return NULL;
	}
	// lc
	if (aacEncoder_SetParam(handle, AACENC_AOT, AOT_AAC_LC) != AACENC_OK) {
		NK_ERROR( "Unable to set the AOT\n");
		return NULL;
	}
	//
	if (aacEncoder_SetParam(handle, AACENC_SAMPLERATE, pEncInfo->u32AudioSamplerate) != AACENC_OK) {
		NK_ERROR( "Unable to set the AOT\n");
		return NULL;
	}
	//
	if (aacEncoder_SetParam(handle, AACENC_CHANNELMODE, mode) != AACENC_OK) {
		NK_ERROR( "Unable to set the channel mode\n");
		return NULL;
	}
	//pcm
	if (aacEncoder_SetParam(handle, AACENC_CHANNELORDER, 1) != AACENC_OK) {
		NK_ERROR( "Unable to set the wav channel order\n");
		return NULL;
	}
	//
	if (aacEncoder_SetParam(handle, AACENC_BITRATE, 32000) != AACENC_OK) {
	    NK_ERROR( "Unable to set the bitrate\n");
	    return NULL;
	}
	if (aacEncoder_SetParam(handle, AACENC_BITRATEMODE, 2) != AACENC_OK) {
	    NK_ERROR( "Unable to set the bitrate\n");
	    return NULL;
	}
	if (aacEncoder_SetParam(handle, AACENC_AFTERBURNER, 0) != AACENC_OK) {
		NK_ERROR( "Unable to set the afterburner mode\n");
		return NULL;
	}
	//ADTS
	if (aacEncoder_SetParam(handle, AACENC_TRANSMUX, TT_MP4_ADTS) != AACENC_OK) {
		NK_ERROR( "Unable to set the ADTS transmux\n");
		return NULL;
	}
	// handle
	if (aacEncEncode(handle, NULL, NULL, NULL, NULL) != AACENC_OK) {
		NK_ERROR( "Unable to initialize the encoder\n");
		return NULL;
	}
	//
	if (aacEncInfo(handle, &aacInfo) != AACENC_OK) {
		NK_ERROR( "Unable to get the encoder info\n");
		return NULL;
	}

	pEncInfo->inputSamples = aacInfo.frameLength;
	pEncInfo->maxOutputBytes = aacInfo.maxOutBufBytes;

	return handle;

	FAILED:
	aacEncClose(&handle);
	return NULL;
}

int NK_AAC_EncodeDeinit(void *handle, NK_ENC_INFO_S *pEncInfo)
{
	HANDLE_AACENCODER aacHandle = (HANDLE_AACENCODER)handle;
	if(NULL == handle || NULL == pEncInfo){
		NK_ERROR("aacHandle is NULL!\n");
		return -1;
	}
	//ringbuf
	if(pEncInfo->pcm_ringbuf)
	{
		nk_ringbuf_delete(pEncInfo->pcm_ringbuf);
		pEncInfo->pcm_ringbuf  = NULL;
	}

	return aacEncClose(&aacHandle);
}

static int __g711_decode(void *pcm_ringbuf, unsigned int ucAudioType, unsigned char* pBuffer, unsigned int nBufferSize)
{
#define __G711_SIZE (320)
	unsigned char decodeData[__G711_SIZE * 2], *ptr = pBuffer;
	unsigned int outSize = 0, left = nBufferSize, decodeSize = 0, ret = 0;

	if(!pBuffer || nBufferSize == 0 || !pcm_ringbuf)
	{
		NK_ERROR("pBuffer is NULL!\n");
		return -1;
	}

	while(left > 0)
	{
		decodeSize = (left > __G711_SIZE ? __G711_SIZE : left);

		if (ucAudioType == NK_AUDIO_ENC_G711U)
		{
			g711_uDec((void *)ptr, decodeSize, decodeData, &outSize);
		}
		else
		{
			g711_aDec((void *)ptr, decodeSize, decodeData, &outSize);
		}

		if(0 != nk_ringbuf_putmem(pcm_ringbuf, (const char*)decodeData, outSize))
		{
			NK_ERROR("AAC Encode ring buf is full!\n");
		}

		ret += outSize;
		ptr += decodeSize;
		left -= decodeSize;
	}

	return ret;
}

int NK_AAC_EncodeFrame(void *handle, NK_ENC_INFO_S *pEncInfo,
	unsigned char *srcBuffer, unsigned int srcBufferSize,
	unsigned char *aacBuffer, unsigned int *aacBufferSize)
{
	int ret = 0;
	unsigned char bufread[2048] = "";
	int avildSize = 0;

	AACENC_ERROR err;
	AACENC_BufDesc in_buf = { 0 }, out_buf = { 0 };
	AACENC_InArgs in_args = { 0 };
	AACENC_OutArgs out_args = { 0 };
	int in_identifier = IN_AUDIO_DATA;
	int out_identifier = OUT_BITSTREAM_DATA;
	void *in_ptr, *out_ptr;

	if(NULL == handle || NULL == pEncInfo)
	{
		NK_ERROR("handle is NULL");
		return -1;
	}

	if(!srcBuffer || !aacBuffer || !aacBufferSize)
	{
		NK_ERROR("buffer is NULL!");
		return -1;
	}

	if(!pEncInfo->pcm_ringbuf)
	{
		NK_ERROR("pcm_ringbuf is NULL!");
		return -1;
	}

	int in_size = pEncInfo->inputSamples, in_elem_size = 2;    // sizeof(short);
	int out_size = pEncInfo->maxOutputBytes, out_elem_size = 1;// sizeof(char);

	if(NK_AUDIO_ENC_PCM == pEncInfo->ucAudioCodec)
	{
		nk_ringbuf_putmem(pEncInfo->pcm_ringbuf, (const char*)srcBuffer, srcBufferSize);
	}
	else if(NK_AUDIO_ENC_G711A == pEncInfo->ucAudioCodec || NK_AUDIO_ENC_G711U == pEncInfo->ucAudioCodec)
	{
		__g711_decode(pEncInfo->pcm_ringbuf, pEncInfo->ucAudioCodec, srcBuffer, srcBufferSize);
	}

	avildSize = nk_ringbuf_data_avail(pEncInfo->pcm_ringbuf);
	if(avildSize >= pEncInfo->inputSamples*2) //2048pcmFAAC
	{
		if(0 == nk_ringbuf_getmem(pEncInfo->pcm_ringbuf, bufread, pEncInfo->inputSamples*2))
		{
			in_ptr = bufread;
			//buff
	        in_args.numInSamples = pEncInfo->inputSamples;
			in_buf.numBufs = 1;
			in_buf.bufs = &in_ptr;
			in_buf.bufferIdentifiers = &in_identifier;
			in_buf.bufSizes = &in_size;
			in_buf.bufElSizes = &in_elem_size;

			out_ptr = aacBuffer;
	        //buff
			out_buf.numBufs = 1;
			out_buf.bufs = &out_ptr;
			out_buf.bufferIdentifiers = &out_identifier;
			out_buf.bufSizes = &out_size;
			out_buf.bufElSizes = &out_elem_size;

	        if ((err = aacEncEncode((HANDLE_AACENCODER)handle, &in_buf, &out_buf, &in_args, &out_args)) != AACENC_OK) {
				NK_ERROR("Encoding failed");
				return -1;
			}

			if(aacBufferSize)
			{
				*aacBufferSize = out_args.numOutBytes;
			}
			return out_args.numOutBytes;
		}
	}

	return 0;
}

void * NK_AAC_DecodeInit()
{
	HANDLE_AACDECODER handle = NULL;

	handle = aacDecoder_Open(TT_MP4_ADTS, 1);
	if (!handle)
	{
		NK_ERROR("aacDecoder_Open failed");
	    return NULL;
	}

	return handle;
}

int NK_AAC_DecodeFillFrames(void *handle, unsigned char *pIndata, unsigned int inSize)
{
	int ret = 0;
	unsigned int inputSize = inSize;
	unsigned int valid = inSize;
	unsigned char *inputdata = pIndata;

	//aac
	ret = aacDecoder_Fill(handle, &inputdata, &inputSize, &valid);

	aacDecoder_GetFreeBytes(handle, &inputSize);

	//NK_INFO("aacDecoder_Fill %d, ret %x, free %d, valid %d", inSize, ret, inputSize, valid);

	if (ret != AAC_DEC_OK)
	{
		NK_ERROR("aacDecoder_Fill is error %d", ret);
		return 0;
	}

	//
	return (int)valid;
}

int NK_AAC_DecodeGetFrame(void *handle, unsigned char *pOutBuff, unsigned int outBuffSize)
{
	int ret = 0;

	//aacPCM
	ret = aacDecoder_DecodeFrame(handle, (short*)pOutBuff, outBuffSize / 2, AACDEC_INTR);

	//CStreamInfo *info;
	//info = aacDecoder_GetStreamInfo(handle);
	//printf("aacNumChannels %d, channelConfig %d, sampleRate %d, aacSampleRate %d, aacSamplesPerFrame %d frameSize %d\n",
	//	info->aacNumChannels, info->channelConfig, info->sampleRate, info->aacSampleRate, info->aacSamplesPerFrame, info->frameSize);

	if (ret == AAC_DEC_NOT_ENOUGH_BITS)
	{
		return 0;
	}

	if (ret != AAC_DEC_OK)
	{
		NK_ERROR("aacDecoder_DecodeFrame is error %x,outSize %d", ret, outBuffSize);
		return -1;
	}

	return outBuffSize;
}

int NK_AAC_DecodeEnd(void *handle)
{
	return aacDecoder_DecodeFrame(handle, NULL, 0, AACDEC_FLUSH | AACDEC_CLRHIST);
}

int NK_AAC_DecodeDeinit(void *handle)
{
	if(handle)
	{
		aacDecoder_Close(handle);
	}

	return 0;
}

#else

void * NK_AAC_EncodeInit(NK_ENC_INFO_S *pEncInfo)
{
	return NULL;
}

int NK_AAC_EncodeDeinit(void *handle, NK_ENC_INFO_S *pEncInfo)
{
	return 0;
}

int NK_AAC_EncodeFrame(void *handle, NK_ENC_INFO_S *pEncInfo,
	unsigned char *srcBuffer, unsigned int srcBufferSize,
	unsigned char *mp3Buffer, unsigned int *mp3BufferSize)
{
	return 0;
}

void * NK_AAC_DecodeInit()
{
	return NULL;
}

int NK_AAC_DecodeFillFrames(void *handle, unsigned char *pIndata, unsigned int inSize)
{
	return -1;
}

int NK_AAC_DecodeGetFrame(void *handle, unsigned char *pOutBuff, unsigned int outBuffSize)
{
	return -1;
}

int NK_AAC_DecodeDeinit(void *handle)
{
	return 0;
}


#endif

#ifdef SUPPORT_AUDIO_MP3

#include "shine/layer3.h"

void * NK_MP3_EncodeInit(NK_ENC_INFO_S *pEncInfo)
{
	unsigned long inputSamples = 0, maxOutputBytes = 0;
    shine_t shineHandle = NULL;
	shine_config_t config;

	if(NULL == pEncInfo)
	{
		NK_ERROR("pEncInfo is NULL!\n");
		return NULL;
	}

	if(pEncInfo->ucAudioCodec >= NK_AUDIO_ENC_Cnt)
	{
		NK_ERROR("Unsupported ucAudioCodec(%d) > %d\n", pEncInfo->ucAudioCodec, NK_AUDIO_ENC_Cnt);
		return NULL;
	}

	if(pEncInfo->ucAudioChannel > 2) //Faac2
	{
		NK_ERROR("Unsupported ucAudioChannel(%d)! max is 2\n", pEncInfo->ucAudioChannel);
		return NULL;
	}

	if(pEncInfo->u32PCMBitSize != 16) //16bit
	{
		NK_ERROR("Unsupported u32PCMBitSize(%d)! only support 16bit\n", pEncInfo->u32PCMBitSize);
		return NULL;
	}

	shine_set_config_mpeg_defaults(&config.mpeg);

	config.mpeg.bitr = 32;
	config.mpeg.mode = (pEncInfo->ucAudioChannel == 1 ? MONO : STEREO);

	config.wave.channels   = (pEncInfo->ucAudioChannel == 1 ? PCM_MONO : PCM_STEREO);
	config.wave.samplerate = pEncInfo->u32AudioSamplerate;


	/* See if samplerate and bitrate are valid */
	if (shine_check_config(config.wave.samplerate, config.mpeg.bitr) < 0)
	{
		NK_ERROR("shine_check_config : unsupported samplerate/bitrate configuration.");
		goto FAILED;
	}

	/* Initiate encoder */
	shineHandle = shine_initialise(&config);
	if(!shineHandle)
	{
		NK_ERROR("shine_initialise : failed");
		goto FAILED;
	}

	pEncInfo->inputSamples = shine_samples_per_pass(shineHandle);
	pEncInfo->maxOutputBytes = 4096;

	//ringbuf
	if(pEncInfo->pcm_ringbuf == NULL)
	{
		pEncInfo->pcm_ringbuf = nk_ringbuf_new(PCM_RINGBUF_SIZE);
		if(pEncInfo->pcm_ringbuf == NULL)
		{
			goto FAILED;
		}
	}

	NK_TRACE("MP3 Encoder init succeed shine_samples_per_pass(shineHandle)=%d !", pEncInfo->inputSamples);

	return shineHandle;

	FAILED:

	if(shineHandle)
	{
		shine_close(shineHandle);
	}

	return NULL;
}

int NK_MP3_EncodeDeinit(void *handle, NK_ENC_INFO_S *pEncInfo)
{
    shine_t shineHandle = (shine_t)handle;
	if(NULL == handle || NULL == pEncInfo)
	{
		NK_ERROR("aacHandle is NULL!\n");
		return -1;
	}

	shine_close(shineHandle);

	return 0;
}

int NK_MP3_EncodeFrame(void *handle, NK_ENC_INFO_S *pEncInfo,
	unsigned char *srcBuffer, unsigned int srcBufferSize,
	unsigned char *mp3Buffer, unsigned int *mp3BufferSize)
{
	int ret = 0;
	unsigned char bufread[4096] = "", *pMP3Encode = NULL;
	int avildSize = 0, mp3Size = 0;
	int16_t *buffer = (short *)bufread;

	if(NULL == handle || NULL == pEncInfo)
	{
		NK_ERROR("handle is NULL");
		return -1;
	}

	if(!srcBuffer || !mp3Buffer || !mp3BufferSize)
	{
		NK_ERROR("buffer is NULL!");
		return -1;
	}

	if(!pEncInfo->pcm_ringbuf)
	{
		NK_ERROR("pcm_ringbuf is NULL!");
		return -1;
	}

	if(NK_AUDIO_ENC_PCM == pEncInfo->ucAudioCodec)
	{
		nk_ringbuf_putmem(pEncInfo->pcm_ringbuf, (const char*)srcBuffer, srcBufferSize);
	}
	else if(NK_AUDIO_ENC_G711A == pEncInfo->ucAudioCodec || NK_AUDIO_ENC_G711U == pEncInfo->ucAudioCodec)
	{
		__g711_decode(pEncInfo->pcm_ringbuf, pEncInfo->ucAudioCodec, srcBuffer, srcBufferSize);
	}

	avildSize = nk_ringbuf_data_avail(pEncInfo->pcm_ringbuf);
	if(avildSize >= pEncInfo->inputSamples * 2) //2048pcmFAAC
	{
		if(0 == nk_ringbuf_getmem(pEncInfo->pcm_ringbuf, bufread, pEncInfo->inputSamples*2))
		{
			//ret = lame_encode_buffer(handle, (short *)bufread, NULL, pEncInfo->inputSamples, mp3Buffer, (int)pEncInfo->maxOutputBytes);
			pMP3Encode = shine_encode_buffer(handle, (int16_t **)&buffer, &mp3Size);

			if(pMP3Encode == NULL)
			{
				NK_ERROR("shine_encode_buffer failed %d", ret);
				return 0;
			}

			if(mp3Size > (int)pEncInfo->maxOutputBytes)
			{
				NK_ERROR("shine_encode_buffer size %d exceed max %d", mp3Size, (int)pEncInfo->maxOutputBytes);
				return 0;
			}

			memcpy(mp3Buffer, pMP3Encode, mp3Size);

			if(mp3BufferSize)
			{
				*mp3BufferSize = mp3Size;
			}

			return mp3Size;
		}
	}

	return 0;
}

#define MINIMP3_ONLY_MP3
#define MINIMP3_IMPLEMENTATION

#include "minimp3.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#define NK_MP3_DECODE_MAX_SIZE (16 * 1024)
typedef struct NK_MP3_DECODE_PARAM
{
	mp3dec_t dec;
	unsigned char decodeBuffer[NK_MP3_DECODE_MAX_SIZE];
	int  decodePos;
	int  decodeAvail;
	int  decodeLastSize;
}NK_MP3_DECODE_S;

void * NK_MP3_DecodeInit()
{
	NK_MP3_DECODE_S *handle;

	handle = malloc(sizeof(NK_MP3_DECODE_S));
	if(handle)
	{
		handle->decodeAvail = 0;
		handle->decodePos = 0;
    	mp3dec_init(&handle->dec);
	}

	return handle;
}

int NK_MP3_DecodeFillFrames(void *handle, unsigned char *pIndata, unsigned int inSize)
{
	int valid = 0;
	unsigned int inputSize = inSize;
	NK_MP3_DECODE_S *md3Handle = (NK_MP3_DECODE_S *)handle;

	if(inSize > (NK_MP3_DECODE_MAX_SIZE - (md3Handle->decodePos + md3Handle->decodeAvail)))
	{
		inputSize = (NK_MP3_DECODE_MAX_SIZE - (md3Handle->decodePos + md3Handle->decodeAvail));
		valid = inSize - inputSize;
	}

	if(inputSize <= 0)
	{
		return inSize;
	}

	memcpy(md3Handle->decodeBuffer + md3Handle->decodePos + md3Handle->decodeAvail, pIndata, inputSize);
	md3Handle->decodeAvail += inputSize;

	//
	return valid;
}

int NK_MP3_DecodeGetFrame(void *handle, unsigned char *pOutBuff, unsigned int outBuffSize)
{
	mp3dec_frame_info_t info;
	int pcmSize = 0, decodeSize = 0;
	NK_MP3_DECODE_S *md3Handle = (NK_MP3_DECODE_S *)handle;

	if(md3Handle->decodeAvail <= 0)
	{
		if (md3Handle->decodeLastSize == 0)
		{
			NK_ERROR("Please Call NK_MP3_DecodeFillFrames to Fill MP3 Data");
		}
		md3Handle->decodeLastSize = 0;
		return 0;
	}
	if (md3Handle->decodeAvail < md3Handle->decodeLastSize && md3Handle->decodeLastSize > 0)
	{
		return 0;
	}

	//do{
	pcmSize = mp3dec_decode_frame(&md3Handle->dec, md3Handle->decodeBuffer + md3Handle->decodePos, md3Handle->decodeAvail, (mp3d_sample_t *)pOutBuff, &info);
	pcmSize *= 2;
	decodeSize = info.frame_bytes;
	//}
	//while(pcmSize == 0 && decodeSize != 0);

	md3Handle->decodeAvail -= decodeSize;
	md3Handle->decodePos += decodeSize;

	if(md3Handle->decodeAvail == 0)
	{
		md3Handle->decodePos = 0;
	}

	//NK_TRACE("pcmSize = %d, decodeSize = %d, decodeAvail %d, decodePos %d", pcmSize, decodeSize, md3Handle->decodeAvail, md3Handle->decodePos);

	md3Handle->decodeLastSize = decodeSize;
	if(pcmSize == 0 || (md3Handle->decodeAvail < md3Handle->decodeLastSize && md3Handle->decodeLastSize > 0))
	{
		if(md3Handle->decodeAvail > 0)
		{
			memcpy(md3Handle->decodeBuffer, md3Handle->decodeBuffer + md3Handle->decodePos, md3Handle->decodeAvail);
		}
		md3Handle->decodePos = 0;
		return pcmSize;
	}

	//
	return pcmSize;
}

int NK_MP3_DecodeDeinit(void *handle)
{
	if(handle)
	{
		free(handle);
	}

	return 0;
}

#else

void * NK_MP3_EncodeInit(NK_ENC_INFO_S *pEncInfo)
{
	return NULL;
}

int NK_MP3_EncodeDeinit(void *handle, NK_ENC_INFO_S *pEncInfo)
{
	return 0;
}

int NK_MP3_EncodeFrame(void *handle, NK_ENC_INFO_S *pEncInfo,
	unsigned char *srcBuffer, unsigned int srcBufferSize,
	unsigned char *mp3Buffer, unsigned int *mp3BufferSize)
{
	return 0;
}

void * NK_MP3_DecodeInit()
{
	return NULL;
}

int NK_MP3_DecodeFillFrames(void *handle, unsigned char *pIndata, unsigned int inSize)
{
	return -1;
}

int NK_MP3_DecodeGetFrame(void *handle, unsigned char *pOutBuff, unsigned int outBuffSize)
{
	return -1;
}

int NK_MP3_DecodeDeinit(void *handle)
{
	return 0;
}


#endif
