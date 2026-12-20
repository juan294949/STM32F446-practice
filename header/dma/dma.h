
#ifndef _DMA_H_
	#define _DMA_H_

typedef enum
{
	DMA_SELECT_1 = 1,
	DMA_SELECT_2 = 2

}DmaSelectEnum;

typedef enum 
{	
  DMA_INVALID_MODE = -10,
  DMA_STREAM_BUSY ,
	INVALID_DST_SRC_OVERLAP,
	INVALID_DST_BUFFER_SIZE,
  INVALID_SRC_BUFFER_SIZE,
	INVALID_ALIGNAMENT,
	INVALID_WORD_SIZE,
	INVALID_SRC_DST,
	INVALID_DMA,
	DMA_FAILURE,
	DMA_SUCCESS

}DmaStatusEnum;

typedef enum
{
  P_TO_P = 0,  // Peripheral-to-memory
  M_TO_P,      // Memory-to-periphera
  M_TO_M       // Memory-to-memory

}DmaModeSelect;

typedef struct
{
	DmaSelectEnum DMA;
  DmaModeSelect Mode;
  unsigned short Stream;
  uint32_t* p_Src;
  uint32_t* p_Dst;
  uint32_t SrcBufferSize;
  uint32_t DstBufferSize;
  uint16_t Words;

}DmaInitParams;



#define MAX_WORDS ( 2 << BIT16 )

#define MAX_DMAS    (2)
#define MAX_STREAMS (8)


static DMA_TypeDef _DMA[MAX_DMAS] = {
                                        DMA1,
                                        DMA2
                                      };

DmaStatusEnum DMACopyStart( DmaInitParams* _DmaInitParams );
DmaStatusEnum dma_init(DmaSelectEnum dma);

#endif /* end of _DMA_H_*/