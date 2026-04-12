#pragma once

#include "CoreMinimal.h"

// 로그 카테고리 선언
DECLARE_LOG_CATEGORY_EXTERN(LogZaka, Log, All);

/**
 * ZAKA 전용 로그 매크로
 * 사용법: ZAKA_LOG("My Message %d", 10);
 */
#define ZAKA_LOG(Format, ...) UE_LOG(LogZaka, Log, TEXT(Format), ##__VA_ARGS__)

/**
 * ZAKA 경고 로그 매크로 (노란색)
 */
#define ZAKA_WARNING(Format, ...) UE_LOG(LogZaka, Warning, TEXT("[%s : %d] " Format), *FString(__FUNCTION__), __LINE__, ##__VA_ARGS__)


/**
 * ZAKA 에러 로그 매크로 (빨간색)
 */
#define ZAKA_ERROR(Format, ...) UE_LOG(LogZaka, Error, TEXT("[%s : %d] " Format), *FString(__FUNCTION__), __LINE__, ##__VA_ARGS__)