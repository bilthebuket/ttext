#include "shared_include/mem.h"
#include "kernel_include/mem.h"
#include "kernel_include/paging.h"

// this shouldnt need to worry about invalidating tlb entries because it gets called before any of the involved virtual addresses are ever accessed
void init_heap(void)
{
	u8 found = 0;
	for (u32 i = KERNEL_VIRTUAL_ADDRESSS / FRAME_SIZE; i < PAGING_TABLE_NUM_PAGES - 1; i++)
	{
		if (root_pt[i].metadata == PDE_UNINITIALIZED)
		{
			root_pt[i].metadata = PAGE_STACK_HEAP;
			if (!found)
			{
				found = 1;
				*(u32*) (kernel_info_physical_location + HEAP_LOCATION_ADDRESS) = i * FRAME_SIZE;
				u32 physical_address;
				map_virtual_to_physical(root_pt, frame_table, i * FRAME_SIZE, FRAME_SIZE, ROOT_PROCESS, &physical_address);

			}
		}
	}
}

void* kmalloc(u32 num_bytes)
{
	PageDirectoryEntry* page_table = (void*) (KERNEL_INFO_VIRTUAL_ADDRESS + ACTIVE_PT_ADDRESS);
}


