#ifndef MEDIA_PLIHANDLER_WRAPPER_H
#define MEDIA_PLIHANDLER_WRAPPER_H

#include <memory>

#include <napi.h>
#include <rtc/rtc.hpp>

#include "thread-safe-callback.h"

class PliHandlerWrapper : public Napi::ObjectWrap<PliHandlerWrapper>
{
public:
  static Napi::FunctionReference constructor;
  static Napi::Object Init(Napi::Env env, Napi::Object exports);
  PliHandlerWrapper(const Napi::CallbackInfo &info);
  ~PliHandlerWrapper();
  std::shared_ptr<rtc::PliHandler> getPliHandlerInstance();

  // Functions
  void addToChain(const Napi::CallbackInfo &info);

  // Callbacks

private:
  std::shared_ptr<rtc::PliHandler> mPliHandlerPtr = nullptr;
  std::unique_ptr<ThreadSafeCallback> mOnPliCallback = nullptr;
};

#endif // MEDIA_PLIHANDLER_WRAPPER_H
