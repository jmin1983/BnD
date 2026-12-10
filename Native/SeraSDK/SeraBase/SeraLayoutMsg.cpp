//
// SeraLayoutMsg.cpp
//
// Library: SeraBase
// Package: SeraSDK
// Module:  SeraBase
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "SeraBase.h"
#include "SeraLayout.h"
#include "SeraLayoutMsg.h"

using namespace Ella;
using namespace Sera;

SeraLayoutMsg::SeraLayoutMsg()
    : E1MessageObject(messageString().copy())
{
}

SeraLayoutMsg::SeraLayoutMsg(const SeraLayout* objectToArchive)
    : E1MessageObject(messageString().copy(), objectToArchive)
{
}

SeraLayoutMsg::~SeraLayoutMsg()
{
}

auto SeraLayoutMsg::createObject() const -> std::shared_ptr<B1Object>
{
    return std::make_shared<SeraLayout>();
}

auto SeraLayoutMsg::toObject() const -> const SeraLayout*
{
    return E1MessageObject::toObject<const SeraLayout*>();
}
