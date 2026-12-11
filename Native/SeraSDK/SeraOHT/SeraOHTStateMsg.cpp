//
// SeraOHTStateMsg.cpp
//
// Library: SeraOHT
// Package: SeraSDK
// Module:  SeraOHT
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "SeraOHT.h"
#include "SeraOHTState.h"
#include "SeraOHTStateMsg.h"

using namespace Ella;
using namespace Sera;

SeraOHTStateMsg::SeraOHTStateMsg()
    : E1MessageObject(messageString().copy())
{
}

SeraOHTStateMsg::SeraOHTStateMsg(const SeraOHTState* objectToArchive)
    : E1MessageObject(messageString().copy(), objectToArchive)
{
}

SeraOHTStateMsg::~SeraOHTStateMsg()
{
}

auto SeraOHTStateMsg::createObject() const -> std::shared_ptr<B1Object>
{
    return std::make_shared<SeraOHTState>();
}

auto SeraOHTStateMsg::toObject() const -> const SeraOHTState*
{
    return E1MessageObject::toObject<const SeraOHTState*>();
}
