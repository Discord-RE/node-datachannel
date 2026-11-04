#include "media-plihandler-wrapper.h"
#include "media-mediahandler-helper.h"

Napi::FunctionReference PliHandlerWrapper::constructor = Napi::FunctionReference();

Napi::Object PliHandlerWrapper::Init(Napi::Env env, Napi::Object exports)
{
  Napi::HandleScope scope(env);

  Napi::Function func = Napi::ObjectWrap<PliHandlerWrapper>::DefineClass(env, "PliHandler",
    {
      // Instance Methods
      InstanceMethod("addToChain", &PliHandlerWrapper::addToChain),
    });

  // If this is not the first call, we don't want to reassign the constructor (hot-reload problem)
  if (constructor.IsEmpty())
  {
    constructor = Napi::Persistent(func);
    constructor.SuppressDestruct();
  }

  exports.Set("PliHandler", func);
  return exports;
}

PliHandlerWrapper::PliHandlerWrapper(const Napi::CallbackInfo &info)
    : Napi::ObjectWrap<PliHandlerWrapper>(info)
{
  Napi::Env env = info.Env();

  if (info.Length() < 1 || !info[0].IsFunction())
  {
    Napi::TypeError::New(env, "onPli callback expected").ThrowAsJavaScriptException();
    return;
  }

  mOnPliCallback = std::make_unique<ThreadSafeCallback>(info[0].As<Napi::Function>());
  std::function<void()> onPli = [this]() {
    if (mOnPliCallback)
      mOnPliCallback->call([this](Napi::Env env, std::vector<napi_value> &args) {});
  };
  mPliHandlerPtr = std::make_shared<rtc::PliHandler>(onPli);
}

PliHandlerWrapper::~PliHandlerWrapper()
{
  mPliHandlerPtr.reset();
  mOnPliCallback.reset();
}

std::shared_ptr<rtc::PliHandler> PliHandlerWrapper::getPliHandlerInstance() { return mPliHandlerPtr; }

void PliHandlerWrapper::addToChain(const Napi::CallbackInfo &info)
{
  auto env = info.Env();
  if (info.Length() < 1 || !info[0].IsObject())
  {
    Napi::TypeError::New(env, "Expected a MediaHandler instance").ThrowAsJavaScriptException();
    return;
  }
  auto mediaHandler = asMediaHandler(info[0].As<Napi::Object>());
  if (!mediaHandler)
  {
    Napi::TypeError::New(env, "Expected a MediaHandler instance. If this error is unexpected, please report a bug!")
        .ThrowAsJavaScriptException();
    return;
  }
  mPliHandlerPtr->addToChain(mediaHandler);
}
