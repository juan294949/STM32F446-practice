#include "../../../stm32f446re-drivers/vendor/ST/Include/stm32f446xx.h"
#include "../../../header/dma/dma.h"
#include "../../../header/common/common.h"

#include <stddef.h>
#include <stdbool.h>

static DMA_Stream_TypeDef _DMA_Streams[MAX_DMAS][MAX_STREAMS] = { 
                                                                {
                                                                  DMA1_Stream0_BASE,
                                                                  DMA1_Stream1_BASE,
                                                                  DMA1_Stream2_BASE,
                                                                  DMA1_Stream3_BASE,
                                                                  DMA1_Stream4_BASE,
                                                                  DMA1_Stream5_BASE,
                                                                  DMA1_Stream6_BASE,
                                                                  DMA1_Stream7_BASE
                                                                },
                                                                {
                                                                  DMA1_Stream0_BASE,
                                                                  DMA1_Stream1_BASE,
                                                                  DMA1_Stream2_BASE,
                                                                  DMA1_Stream3_BASE,
                                                                  DMA1_Stream4_BASE,
                                                                  DMA1_Stream5_BASE,
                                                                  DMA1_Stream6_BASE,
                                                                  DMA1_Stream7_BASE
                                                                }

                                                              };


/***********************************************************************************************
* @brief: Check the EN bit. enable/flag stream ready when read low.
* @note: -This bit is set and cleared by software.
*           0: Stream disabled
*           1: Stream enabled
*        -This bit is cleared by hardware on following events:
*           On a DMA end of transfer (stream ready to be configured)
*           If a transfer error occurs on the AHB master buses.
*           When the FIFO threshold on memory AHB port is not compatible with the burst size.
*
* @return: 
*
************************************************************************************************/
static DmaStatusEnum IsDMAStreamReady( DmaSelectEnum DMA , unsigned short Stream , uint32_t* p_enable )
{
  DmaStatusEnum DmaStatus = INVALID_DMA;

  // Only select beetween 2 DMAs.
  if( DMA == DMA_SELECT_1 || DMA == DMA_SELECT_2 )
  {
    *p_enable = !READ_BIT(_DMA_Streams[DMA][Stream].CR, DMA_SxCR_EN_Msk );
    DmaStatus = DMA_SUCCESS;
  }

  return DmaStatus;
}


/***********************************************************************************************
* @brief: Enables the clock source for the selected DMA.
* @details: The two DMA controllers (DMA1, DMA2) have 8 streams each, dedicated to managing
*           memory access requests from one or more peripherals.Dual AHB master bus architecture, 
*           one dedicated to memory accesses and one dedicated to peripheral accesses
* @attention: DMA1 for peripherals.
*             DMA2 for memory to memory.
* @param: dma Receives a enumeration from DmaSelectEnum with the selected DMA to enable.
*
************************************************************************************************/
static DmaStatusEnum EnableDMAClockSource(DmaSelectEnum dma)
{
  DmaStatusEnum ret_status = INVALID_DMA;

  switch (dma)
  {
    case DMA_SELECT_1:
    {
      // configure clock source.
      if( ! (RCC->AHB1ENR & (RCC_AHB1ENR_DMA1EN)) )
      {
        // Enable DMA1 clock source.
      	RCC->AHB1ENR |= RCC_AHB1ENR_DMA1EN;

        // check the if DMA1 is now enabled.
      	ret_status = (DmaStatusEnum)( RCC->AHB1ENR & RCC_AHB1ENR_DMA1EN );
      }
      break;
    }
    case DMA_SELECT_2:
    {
      // configure clock source.
      if( ! (RCC->AHB1ENR & (RCC_AHB1ENR_DMA2EN)) )
      {
        // Enable DMA2 clock source.
      	RCC->AHB1ENR |= RCC_AHB1ENR_DMA2EN; 
      	// check the if DMA2 is now enabled.
      	ret_status = (DmaStatusEnum)( RCC->AHB1ENR & RCC_AHB1ENR_DMA2EN );
      }
      break;
    }
  }

  return ret_status;
}

/***********************************************************************************************
* @brief: Validate buffer and transfer size.
* @param: DMA : 
*         Src :
*         Dst :
*         Words : Number of words to read.
*
************************************************************************************************/
static DmaStatusEnum DMAValidateTransfer(DmaInitParams* _DmaInitParams )
{
  DmaStatusEnum DMAStatus = INVALID_DMA;

  // Only select beetween 2 DMAs.
  if( _DmaInitParams->DMA == DMA_SELECT_1 || _DmaInitParams->DMA == DMA_SELECT_2 )
  {
    //  The word count must be between 1 and 65535.
    if (  ! ( _DmaInitParams->Words > 0 && _DmaInitParams->Words <= MAX_WORDS ) )
    {
      DMAStatus = INVALID_WORD_SIZE;
    }
    else
    {
      if( ! ( _DmaInitParams->p_Src != NULL && _DmaInitParams->p_Dst != NULL ) )
      {
        DMAStatus = INVALID_SRC_DST;
      }
      else
      {
        // Both addresses must be divisible by 4.
        if( ! ( ( (uintptr_t )_DmaInitParams->p_Src % 4u == 0u ) && ( (uintptr_t )_DmaInitParams->p_Dst % 4u == 0u ) ) )
        {
          DMAStatus = INVALID_ALIGNAMENT;
        }
        else
        {
          // The destination must have room for the requested words.
          uint32_t* p_DstStart = _DmaInitParams->p_Dst;
          uint32_t* p_DstEnd = _DmaInitParams->p_Dst + _DmaInitParams->Words;
          while( p_DstStart <= p_DstEnd )
          {
            p_DstStart++;
          }
          if( ! ( p_DstStart <=  p_DstEnd ) )
          {
            DMAStatus = INVALID_DST_BUFFER_SIZE;
          }
          else
          {
            // check that the two memory ranges do not overlap.
            p_DstStart = _DmaInitParams->p_Dst;
            if ( ! ( p_DstStart > _DmaInitParams->p_Src ) )
            {
              while( p_DstStart <= p_DstEnd )
              {
                p_DstStart++;
                if( p_DstStart == _DmaInitParams->p_Src )
                {
                  DMAStatus = INVALID_DST_SRC_OVERLAP;
                  break;
                }
              }
              if ( DMAStatus != INVALID_DST_SRC_OVERLAP )
              {
                // The source buffer must provide at least as many valid words as you ask DMA to read.
                if( ! ( _DmaInitParams->SrcBufferSize*4u >= _DmaInitParams->Words*4u ) )
                {
                  DMAStatus = INVALID_SRC_BUFFER_SIZE;
                }
                else
                {
                  DMAStatus = DMA_SUCCESS;
                }
              }
            }
          } 
        }
      }
    }
  }
  return DMAStatus;
}

/***********************************************************************************************
* @brief Clear Stream flags.
* @param _DmaInitParams
*
************************************************************************************************/
static void DMAClearStreamFlags( DmaInitParams* _DmaInitParams )
{ 
  uint32_t mask = ( 
                    DMA_LIFCR_CFEIF0  | DMA_LIFCR_CDMEIF0 | DMA_LIFCR_CTEIF0  |
                    DMA_LIFCR_CHTIF0  | DMA_LIFCR_CTCIF0 
                  );

    switch (_DmaInitParams->Stream)
    {
        case 0:
        case 4:
            break;

        case 1:
        case 5:
            mask = mask << 6;
            break;

        case 2:
        case 6:
            mask = mask << 16;
            break;

        case 3:
        case 7:
            mask = mask << 22;
            break;
    }

    if (_DmaInitParams->Stream < 4)
    {
      WRITE_REG(_DMA[_DmaInitParams->DMA - 1 ].LIFCR, mask);
    }
    else
    {
      WRITE_REG(_DMA[_DmaInitParams->DMA - 1 ].HIFCR, mask);
    }
}

/***********************************************************************************************
* @brief Configure DMA stream.
* @param _DmaInitParams
*
************************************************************************************************/
static DmaStatusEnum DMASetStreamMode( DmaInitParams* _DmaInitParams )
{
  // Mode selection for DMA tranfers.
  DmaStatusEnum DmaStatus =  DMA_INVALID_MODE;
  DmaModeSelect Mode = _DmaInitParams->Mode;

  if( Mode >= P_TO_P && Mode <= M_TO_M )
  {
    switch ( _DmaInitParams->Mode )
    {
      case ( P_TO_P ):
        _DMA_Streams[ _DmaInitParams->DMA -1 ][ _DmaInitParams->Stream ].CR &= ~DMA_SxCR_DIR_Msk;
        break;
      case ( M_TO_P ):
        _DMA_Streams[ _DmaInitParams->DMA -1 ][ _DmaInitParams->Stream ].CR &= ~DMA_SxCR_DIR_Msk;
        _DMA_Streams[ _DmaInitParams->DMA -1 ][ _DmaInitParams->Stream ].CR |= DMA_SxCR_DIR_0;
        break;
      case ( M_TO_M ):
        _DMA_Streams[ _DmaInitParams->DMA -1 ][ _DmaInitParams->Stream ].CR &= ~DMA_SxCR_DIR_Msk;
        _DMA_Streams[ _DmaInitParams->DMA -1 ][ _DmaInitParams->Stream ].CR |= DMA_SxCR_DIR_1;
        break;
    }
    DmaStatus = DMA_SUCCESS;
  }
  return DmaStatus;
}

/***********************************************************************************************
* @brief Configure DMA stream.
* @param _DmaInitParams
*
************************************************************************************************/
static DmaStatusEnum DMAConfigureStream( DmaInitParams* _DmaInitParams )
{
  DmaStatusEnum DmaStatus = DMA_FAILURE;

  /* DIR: select memory-to-memory.
   - PINC: enable source-address increment.
   - MINC: enable destination-address increment.
   - PSIZE: select 32-bit source transfers.
   - MSIZE: select 32-bit destination transfers.
   - CIRC: disable circular mode.
   - DBM: disable double-buffer mode.
   - PBURST: select single transfers.
   - MBURST: select single transfers.
   - PFCTRL: select DMA flow control.
   - Disable all stream interrupts for this polling exercise.
   */
  
  // Select memory-to-memory.
  if ( !DMASetStreamMode( _DmaInitParams ) )
  {
    // EN: Enable source-address increment.
    if( !READ_BIT(_DMA_Streams[ _DmaInitParams->DMA - 1 ][ _DmaInitParams->Stream ].CR, DMA_SxCR_EN_Pos ) )
    {
      //PINC: enable source-address increment.
      SET_BIT( _DMA_Streams[ _DmaInitParams->DMA - 1 ][ _DmaInitParams->Stream ].CR , DMA_SxCR_PINC_Pos );

      //MINC: enable destination-address increment.
      SET_BIT( _DMA_Streams[ _DmaInitParams->DMA - 1 ][ _DmaInitParams->Stream ].CR , DMA_SxCR_MINC_Pos );
      
      //PSIZE: select 32-bit source transfers.
      SET_BIT( _DMA_Streams[ _DmaInitParams->DMA - 1 ][ _DmaInitParams->Stream ].CR , DMA_SxCR_PSIZE_1 );

      //
    }
   
  }

  return DmaStatus;
}


/***********************************************************************************************
* @brief Initialize the DMA selected.
* @param DMA
*
************************************************************************************************/
DmaStatusEnum DMAInit(DmaSelectEnum DMA)
{
  DmaStatusEnum DMAStatus = INVALID_DMA;

  // Only select beetween 2 DMAs.
  if( DMA == DMA_SELECT_1 || DMA == DMA_SELECT_2 )
  {
    // Initialize the DMA that is required to be used.
    DMAStatus = EnableDMAClockSource(DMA);
  }

  return DMAStatus;
}

/***********************************************************************************************
* @brief: Configure DMAx and stream. Then , start one memory to memory copy.
* @param: DMA : 
*         Src :
*         Dst :
*         Words : 
*
************************************************************************************************/
DmaStatusEnum DMACopyStart( DmaInitParams* _DmaInitParams )
{
  DmaStatusEnum DMAStatus = DMA_FAILURE;
  uint32_t* StreamReady = ( (void*) 0 );

  // Validate the buffers and transfer size.
  if( ! DMAValidateTransfer( _DmaInitParams ) )
  {
    // DMAStatus must resturn DMA_SUCCESS and StreamReady must dereference to a value of 0.
    if( ! GetDMAStreamEnable( _DmaInitParams->DMA,_DmaInitParams->Stream, &StreamReady ) )
    {
      if( ! ( *StreamReady ) )
      {
        DMAStatus = DMA_STREAM_BUSY;
      }
      else
      {
        // clear previous stream flags.
        DMAClearStreamFlags( _DmaInitParams );
        DMAConfigureStream( _DmaInitParams );

      }
    }
  }
  return DMAStatus;
}

/***********************************************************************************************
* @brief 
* @param dma
*
************************************************************************************************/
DmaStatusEnum write_memory_to_memory( DmaInitParams* _DmaInitParams )
{
  
}