
/*
 *   Header [rose_arena.h]
 */

ROSE_Arena* ROSE_ArenaCreate(const size_t capacity)
{
	arena_t *arena = calloc(1, sizeof(arena_t));
	if (arena == nullptr)
		return nullptr;
	
	arena->capacity = capacity;
	arena->memory = nullptr;
	
	if (capacity != 0) {
		arena->memory = calloc(capacity, sizeof(uint8_t));
		if (arena->memory == nullptr) {
			free(arena);
			return nullptr;
		}
	}
	
	return arena;
}

void ROSE_ArenaDestroy(arena_t* arena)
{
	if (arena == nullptr)
		return;
	
	free(arena->memory);
	free(arena);
}

void* ROSE_ArenaAllocate(void* handle, const size_t size)
{
	if (handle == nullptr || size == 0)
		return nullptr;
	
	const auto arena = (arena_t*)handle;
	constexpr size_t alignment = alignof(max_align_t);
	const size_t remainder = arena->index % alignment;
	const size_t remaining = arena->capacity - arena->index;
	
	const size_t padding =
		remainder == 0 ?
		0 : alignment - remainder;
	
	if (padding > remaining || size > remaining - padding)
		return nullptr;
	
	const size_t start = arena->index + padding;
	arena->index = start + size;
	return arena->memory + start;
}

void ROSE_ArenaFree()