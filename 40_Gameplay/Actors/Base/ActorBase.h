    #pragma once

    #include <string>
    #include <utility>
    #include "10_Core/Math/Matrix.h"

    class ActorBase
    {
    public:
        explicit ActorBase(std::string id) : actorID_(std::move(id)) {}
        virtual ~ActorBase() = default;

        virtual void Init() = 0;
        virtual void Reset() = 0;
        virtual void Update(float deltaTime) = 0;
        virtual void Draw() const = 0;

        // 位置
        const Vec3& GetPosition() const { return position_; }
        void SetPosition(const Vec3& position) { position_ = position; }

		const Vec3& GetScale() const { return { scale_ }; } // デフォルトは1.0f
		//void SetScale(const Vec3& scale) { scale_ = scale; } // デフォルトは1.0f
        // 回転
        Vec3 GetRotation() const { return { pitch_, yaw_, 0.0f }; }
        void SetRotation(const Vec3& rotation) { pitch_ = rotation.x; yaw_ = rotation.y; }

        float GetYaw() const { return yaw_; }
        void SetYaw(float yaw) { yaw_ = yaw; }

        float GetPitch() const { return pitch_; }
        void SetPitch(float pitch) { pitch_ = pitch; }

        const std::string& GetIdentifier() const { return actorID_; }
	    void SetIdentifier(const std::string& id) { actorID_ = id; }

        // 親子関係
        void SetOwner(ActorBase& owner)
        {
            owner_ = &owner;

            // 最初に設定された親を記憶する
            if (!defaultOwner_) defaultOwner_ = &owner;
        }

        void ClearOwner() { owner_ = nullptr; }

        // 最初に設定された親に戻す
        void ResetOwner() { owner_ = defaultOwner_; }

        ActorBase* GetOwner() const { return owner_; }

        // ローカル行列
        Matrix4 GetLocalMatrix() const
        {
            return Matrix4::CreateRotationXYZ(GetRotation())
                * Matrix4::CreateTranslation(position_);
        }

        // ワールド行列
        Matrix4 GetWorldMatrix() const { 
            if (!owner_) return GetLocalMatrix();
            return GetLocalMatrix() * owner_->GetWorldMatrix();
	    }

        // ワールド座標・ワールド回転
        Vec3 GetWorldPosition() const;
        Vec3 GetWorldRotation() const;

		void SetActive(bool active) { isActive_ = active; }
		bool IsActive() const { return isActive_; }
    protected:
        std::string actorID_;
        Vec3 position_{};
		Vec3 scale_{ 1.0f, 1.0f, 1.0f };    //rei shirann
        float yaw_{};
        float pitch_{};
        ActorBase* owner_{ nullptr };
        ActorBase* defaultOwner_{ nullptr };
		bool isActive_{ true };
    };