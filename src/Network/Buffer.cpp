/*
 * Copyright (c) 2016 The MediaToolKit project authors. All Rights Reserved.
 *
 * This file is part of MediaToolKit(https://github.com/ZLMediaKit/MediaToolKit).
 *
 * Use of this source code is governed by MIT license that can be found in the
 * LICENSE file in the root of the source tree. All contributing project authors
 * may be found in the AUTHORS file in the root of the source tree.
 */

#include <cstdlib>
#include "Buffer.h"
#include "Util/onceToken.h"

namespace toolkit {

StatisticImp(Buffer)
StatisticImp(BufferRaw)
StatisticImp(BufferLikeString)

BufferRaw::Ptr BufferRaw::create(size_t size) {
    return Ptr(new BufferRaw(size));
}

}//namespace toolkit
