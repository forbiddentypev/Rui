#include <PCH/PCH.h>

#include "Models/Interface/ModelClient.h"

namespace Wryden
{

GenerationHandle::GenerationHandle(std::shared_future<GenerationResult> Result,
                                   std::shared_ptr<std::atomic<bool>> CancelFlag)
    : Future(std::move(Result)), CancelFlag(std::move(CancelFlag))
{
}

bool GenerationHandle::Valid() const
{
    return Future.valid();
}

GenerationResult GenerationHandle::Wait() const
{
    if (!Future.valid())
    {
        return {false, false, "Generation was not started."};
    }
    return Future.get();
}

void GenerationHandle::Cancel()
{
    if (CancelFlag)
    {
        CancelFlag->store(true);
    }
}

GenerationHandle ModelClient::GenerateAsync(const std::vector<ChatMessage>& Messages,
                                            const TokenCallback& OnToken)
{
    auto CancelFlag = std::make_shared<std::atomic<bool>>(false);
    std::shared_future<GenerationResult> Future =
        std::async(std::launch::async,
                   [this, Messages, OnToken, CancelFlag]() mutable
                   {
                       return Generate(Messages, OnToken, *CancelFlag);
                   }).share();
    return GenerationHandle(std::move(Future), std::move(CancelFlag));
}

}
