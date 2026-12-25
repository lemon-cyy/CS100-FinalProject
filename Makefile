include framework.mk

# 不会自动扫描游戏源码。新增 .cpp 时，请自己写编译规则，并将对应的 .o 加入 GAME_OBJS 参与最终链接。
GAME_OBJS := \
    $(BUILD_DIR)/obj/GameWorld/GameWorld.o \
    $(BUILD_DIR)/obj/GameObject/GameObject.o

$(PROGRAM): $(FRAMEWORK_OBJS) $(GAME_OBJS) $(THIRD_PARTY_LIBS) Makefile framework.mk
	$(CXX) $(LDFLAGS) $(FRAMEWORK_OBJS) $(GAME_OBJS) $(THIRD_PARTY_LIBS) $(LDLIBS) -o $@

$(BUILD_DIR)/obj/GameWorld/GameWorld.o: src/GameWorld/GameWorld.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(PROJECT_CPPFLAGS) $(CXXFLAGS) $(PHYSICS_FP_FLAGS) -c $< -o $@

$(BUILD_DIR)/obj/GameObject/GameObject.o: src/GameObject/GameObject.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(PROJECT_CPPFLAGS) $(CXXFLAGS) $(PHYSICS_FP_FLAGS) -c $< -o $@

-include $(GAME_OBJS:.o=.d)
