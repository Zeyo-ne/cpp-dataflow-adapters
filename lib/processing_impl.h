#pragma once

// этот файл просто собирает все заголовки адаптеров в одном месте. саму
// логику он не реализует: каждая сущность живёт в своём отдельном файле.
#include "processing/aggregate_by_key.h" // IWYU pragma: export
#include "processing/as_vector.h"        // IWYU pragma: export
#include "processing/common.h"           // IWYU pragma: export
#include "processing/data_flow.h"        // IWYU pragma: export
#include "processing/dir.h"              // IWYU pragma: export
#include "processing/drop_nullopt.h"     // IWYU pragma: export
#include "processing/filter.h"           // IWYU pragma: export
#include "processing/join.h"             // IWYU pragma: export
#include "processing/open_files.h"       // IWYU pragma: export
#include "processing/out.h"              // IWYU pragma: export
#include "processing/split.h"            // IWYU pragma: export
#include "processing/split_expected.h"   // IWYU pragma: export
#include "processing/transform.h"        // IWYU pragma: export
#include "processing/write.h"            // IWYU pragma: export
