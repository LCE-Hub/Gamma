#pragma once
#include "Gamma.h"
#include <cstring>
#include <unordered_map>
#include <vector>
namespace Gamma
{
	template <typename Fn>
	inline void* AddressOf(Fn function)
	{
		void* address = nullptr;
		static_assert(sizeof(Fn) == sizeof(void*), "unsupported function pointer size");
		std::memcpy(&address, &function, sizeof(address));
		return address;
	}

	inline std::vector<void*>& TargetList()
	{
		static std::vector<void*> targets;
		return targets;
	}

	inline std::unordered_map<void*, void*>& OriginalTable()
	{
		static std::unordered_map<void*, void*> originals;
		return originals;
	}

	inline const GammaHost*& ActiveHost()
	{
		static const GammaHost* host = nullptr;
		return host;
	}

	template <typename Fn>
	inline Fn Original(Fn detour)
	{
		auto it = OriginalTable().find(AddressOf(detour));
		return it != OriginalTable().end() ? reinterpret_cast<Fn>(it->second) : nullptr;
	}

	class Mixin
	{
	public:
		virtual ~Mixin() = default;
		virtual void Install(const GammaHost* host) = 0;
		void Uninstall(const GammaHost* host)
		{
			if (host && host->Unhook)
			{
				for (void* target : m_targets)
				{
					host->Unhook(target);
				}
			}
			m_targets.clear();
		}

	protected:
		void Bind(const GammaHost* host, const char* className, const char* methodName, void* detour)
		{
			if (!host || !host->Hook)
			{
				return;
			}
			void* original = nullptr;
			void* target = host->Hook(className, methodName, detour, &original);
			if (target)
			{
				m_targets.push_back(target);
				TargetList().push_back(target);
				OriginalTable()[detour] = original;
			}
			else if (host->Log)
			{
				host->Log("Gamma: failed to bind %s::%s", className, methodName);
			}
		}

	private:
		std::vector<void*> m_targets;
	};

	inline std::vector<Mixin*>& MixinList()
	{
		static std::vector<Mixin*> list;
		return list;
	}

	class MixinRegistrar
	{
	public:
		explicit MixinRegistrar(Mixin* mixin)
			: m_mixin(mixin)
		{
			MixinList().push_back(mixin);
		}

		~MixinRegistrar()
		{
			auto& list = MixinList();
			for (size_t i = 0; i < list.size(); ++i)
			{
				if (list[i] == m_mixin)
				{
					list.erase(list.begin() + static_cast<ptrdiff_t>(i));
					break;
				}
			}
		}

	private:
		Mixin* m_mixin;
	};

	inline void InstallMixins(const GammaHost* host)
	{
		ActiveHost() = host;
		for (Mixin* mixin : MixinList())
		{
			mixin->Install(host);
		}
	}

	inline void UninstallMixins()
	{
		const GammaHost* host = ActiveHost();
		for (Mixin* mixin : MixinList())
		{
			mixin->Uninstall(host);
		}
		OriginalTable().clear();
		TargetList().clear();
		ActiveHost() = nullptr;
	}
}

#define GAMMA_MIXIN(Name) struct Name : ::Gamma::Mixin {void Install(const ::GammaHost* host) override {(void)host;
#define GAMMA_MIXIN_METHOD(ClassName, MethodName, Detour) Bind(host, #ClassName, #MethodName, ::Gamma::AddressOf(Detour));
#define GAMMA_MIXIN_END(Name) }}; static Name s_mixin_##Name; static ::Gamma::MixinRegistrar s_registrar_##Name(&s_mixin_##Name);
