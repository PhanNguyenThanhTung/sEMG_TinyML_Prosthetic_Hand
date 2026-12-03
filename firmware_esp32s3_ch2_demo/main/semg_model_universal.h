// CH2-Only 15-tree Random Forest header compatible with emlearn firmware API
// Features: [CH1_RMS, CH1_MAV, CH1_WL, CH1_ZC, CH2_RMS, CH2_MAV, CH2_WL, CH2_ZC]
// Active split features: CH2 ONLY (indices 4, 5, 6, 7); CH1 is ignored.
// Classes : 0=REST, 1=CLOSE, 2=OPEN
#include <stdint.h>

static inline int32_t semg_gesture_model_tree_0(const int16_t *features, int32_t features_length) {
    (void)features_length;
    if (features[6] <= -626) {
        if (features[4] <= -649) {
            return 0;
        } else {
            if (features[5] <= -445) {
                return 1;
            } else {
                return 0;
            }
        }
    } else {
        if (features[6] <= 198) {
            if (features[7] <= 616) {
                if (features[6] <= 69) {
                    return 1;
                } else {
                    return 1;
                }
            } else {
                return 2;
            }
        } else {
            if (features[7] <= 258) {
                if (features[4] <= 444) {
                    return 2;
                } else {
                    return 2;
                }
            } else {
                if (features[7] <= 616) {
                    return 2;
                } else {
                    return 2;
                }
            }
        }
    }
}

static inline int32_t semg_gesture_model_tree_1(const int16_t *features, int32_t features_length) {
    (void)features_length;
    if (features[6] <= -704) {
        return 0;
    } else {
        if (features[6] <= 143) {
            if (features[7] <= 1151) {
                if (features[6] <= 84) {
                    return 1;
                } else {
                    return 1;
                }
            } else {
                return 2;
            }
        } else {
            if (features[7] <= 80) {
                if (features[7] <= -1260) {
                    return 1;
                } else {
                    return 2;
                }
            } else {
                if (features[6] <= 250) {
                    return 2;
                } else {
                    return 2;
                }
            }
        }
    }
}

static inline int32_t semg_gesture_model_tree_2(const int16_t *features, int32_t features_length) {
    (void)features_length;
    if (features[4] <= -649) {
        if (features[4] <= -714) {
            return 0;
        } else {
            return 0;
        }
    } else {
        if (features[6] <= 183) {
            if (features[5] <= -535) {
                if (features[5] <= -590) {
                    return 1;
                } else {
                    return 0;
                }
            } else {
                if (features[6] <= 66) {
                    return 1;
                } else {
                    return 1;
                }
            }
        } else {
            if (features[7] <= -1349) {
                return 1;
            } else {
                if (features[6] <= 247) {
                    return 2;
                } else {
                    return 2;
                }
            }
        }
    }
}

static inline int32_t semg_gesture_model_tree_3(const int16_t *features, int32_t features_length) {
    (void)features_length;
    if (features[4] <= -662) {
        if (features[4] <= -714) {
            return 0;
        } else {
            return 0;
        }
    } else {
        if (features[6] <= 60) {
            if (features[6] <= -739) {
                return 0;
            } else {
                if (features[6] <= 9) {
                    return 1;
                } else {
                    return 1;
                }
            }
        } else {
            if (features[7] <= 258) {
                if (features[5] <= 303) {
                    return 2;
                } else {
                    return 1;
                }
            } else {
                if (features[7] <= 973) {
                    return 2;
                } else {
                    return 2;
                }
            }
        }
    }
}

static inline int32_t semg_gesture_model_tree_4(const int16_t *features, int32_t features_length) {
    (void)features_length;
    if (features[6] <= -710) {
        return 0;
    } else {
        if (features[6] <= 125) {
            if (features[6] <= 10) {
                if (features[5] <= -541) {
                    return 1;
                } else {
                    return 1;
                }
            } else {
                if (features[4] <= 160) {
                    return 2;
                } else {
                    return 1;
                }
            }
        } else {
            if (features[7] <= -992) {
                if (features[4] <= 968) {
                    return 1;
                } else {
                    return 2;
                }
            } else {
                if (features[7] <= 973) {
                    return 2;
                } else {
                    return 2;
                }
            }
        }
    }
}

static inline int32_t semg_gesture_model_tree_5(const int16_t *features, int32_t features_length) {
    (void)features_length;
    if (features[6] <= -626) {
        if (features[4] <= -714) {
            return 0;
        } else {
            if (features[6] <= -722) {
                return 0;
            } else {
                return 0;
            }
        }
    } else {
        if (features[6] <= 211) {
            if (features[6] <= 14) {
                if (features[4] <= -454) {
                    return 1;
                } else {
                    return 1;
                }
            } else {
                if (features[5] <= 141) {
                    return 2;
                } else {
                    return 1;
                }
            }
        } else {
            if (features[7] <= -903) {
                return 1;
            } else {
                if (features[7] <= 80) {
                    return 2;
                } else {
                    return 2;
                }
            }
        }
    }
}

static inline int32_t semg_gesture_model_tree_6(const int16_t *features, int32_t features_length) {
    (void)features_length;
    if (features[6] <= -585) {
        if (features[4] <= -649) {
            return 0;
        } else {
            return 0;
        }
    } else {
        if (features[7] <= 80) {
            if (features[6] <= 166) {
                if (features[5] <= -535) {
                    return 1;
                } else {
                    return 1;
                }
            } else {
                if (features[5] <= 505) {
                    return 2;
                } else {
                    return 1;
                }
            }
        } else {
            if (features[4] <= -73) {
                if (features[6] <= -6) {
                    return 1;
                } else {
                    return 2;
                }
            } else {
                if (features[6] <= 250) {
                    return 1;
                } else {
                    return 2;
                }
            }
        }
    }
}

static inline int32_t semg_gesture_model_tree_7(const int16_t *features, int32_t features_length) {
    (void)features_length;
    if (features[6] <= -626) {
        if (features[6] <= -688) {
            return 0;
        } else {
            return 0;
        }
    } else {
        if (features[6] <= 125) {
            if (features[6] <= 10) {
                if (features[5] <= -541) {
                    return 1;
                } else {
                    return 1;
                }
            } else {
                if (features[5] <= 210) {
                    return 2;
                } else {
                    return 1;
                }
            }
        } else {
            if (features[7] <= -456) {
                if (features[6] <= 495) {
                    return 1;
                } else {
                    return 2;
                }
            } else {
                if (features[7] <= 973) {
                    return 2;
                } else {
                    return 2;
                }
            }
        }
    }
}

static inline int32_t semg_gesture_model_tree_8(const int16_t *features, int32_t features_length) {
    (void)features_length;
    if (features[6] <= -684) {
        return 0;
    } else {
        if (features[7] <= 437) {
            if (features[6] <= 166) {
                if (features[4] <= -567) {
                    return 1;
                } else {
                    return 1;
                }
            } else {
                if (features[7] <= -1349) {
                    return 1;
                } else {
                    return 2;
                }
            }
        } else {
            if (features[6] <= 0) {
                return 1;
            } else {
                if (features[7] <= 616) {
                    return 2;
                } else {
                    return 2;
                }
            }
        }
    }
}

static inline int32_t semg_gesture_model_tree_9(const int16_t *features, int32_t features_length) {
    (void)features_length;
    if (features[6] <= -677) {
        return 0;
    } else {
        if (features[6] <= 124) {
            if (features[7] <= 1151) {
                if (features[5] <= -424) {
                    return 1;
                } else {
                    return 1;
                }
            } else {
                return 2;
            }
        } else {
            if (features[6] <= 399) {
                if (features[5] <= 348) {
                    return 2;
                } else {
                    return 1;
                }
            } else {
                if (features[7] <= 80) {
                    return 2;
                } else {
                    return 2;
                }
            }
        }
    }
}

static inline int32_t semg_gesture_model_tree_10(const int16_t *features, int32_t features_length) {
    (void)features_length;
    if (features[6] <= -626) {
        if (features[6] <= -704) {
            return 0;
        } else {
            if (features[6] <= -654) {
                return 0;
            } else {
                return 0;
            }
        }
    } else {
        if (features[6] <= 127) {
            if (features[6] <= -585) {
                return 1;
            } else {
                if (features[7] <= 437) {
                    return 1;
                } else {
                    return 1;
                }
            }
        } else {
            if (features[7] <= 258) {
                if (features[6] <= 408) {
                    return 1;
                } else {
                    return 2;
                }
            } else {
                if (features[6] <= 247) {
                    return 2;
                } else {
                    return 2;
                }
            }
        }
    }
}

static inline int32_t semg_gesture_model_tree_11(const int16_t *features, int32_t features_length) {
    (void)features_length;
    if (features[6] <= -649) {
        if (features[6] <= -710) {
            return 0;
        } else {
            return 0;
        }
    } else {
        if (features[6] <= 166) {
            if (features[6] <= 18) {
                if (features[5] <= -495) {
                    return 1;
                } else {
                    return 1;
                }
            } else {
                if (features[4] <= 169) {
                    return 2;
                } else {
                    return 1;
                }
            }
        } else {
            if (features[7] <= 80) {
                if (features[5] <= 305) {
                    return 2;
                } else {
                    return 1;
                }
            } else {
                if (features[6] <= 247) {
                    return 2;
                } else {
                    return 2;
                }
            }
        }
    }
}

static inline int32_t semg_gesture_model_tree_12(const int16_t *features, int32_t features_length) {
    (void)features_length;
    if (features[6] <= -586) {
        if (features[4] <= -662) {
            return 0;
        } else {
            return 0;
        }
    } else {
        if (features[6] <= 131) {
            if (features[6] <= 14) {
                if (features[4] <= -454) {
                    return 1;
                } else {
                    return 1;
                }
            } else {
                if (features[5] <= 126) {
                    return 2;
                } else {
                    return 1;
                }
            }
        } else {
            if (features[6] <= 371) {
                if (features[5] <= 306) {
                    return 2;
                } else {
                    return 1;
                }
            } else {
                if (features[7] <= -99) {
                    return 2;
                } else {
                    return 2;
                }
            }
        }
    }
}

static inline int32_t semg_gesture_model_tree_13(const int16_t *features, int32_t features_length) {
    (void)features_length;
    if (features[6] <= -632) {
        if (features[5] <= -703) {
            return 0;
        } else {
            if (features[5] <= -566) {
                return 1;
            } else {
                return 0;
            }
        }
    } else {
        if (features[6] <= 124) {
            if (features[6] <= 17) {
                if (features[5] <= -494) {
                    return 1;
                } else {
                    return 1;
                }
            } else {
                if (features[5] <= 52) {
                    return 2;
                } else {
                    return 1;
                }
            }
        } else {
            if (features[7] <= 80) {
                if (features[5] <= 283) {
                    return 2;
                } else {
                    return 1;
                }
            } else {
                if (features[6] <= 247) {
                    return 2;
                } else {
                    return 2;
                }
            }
        }
    }
}

static inline int32_t semg_gesture_model_tree_14(const int16_t *features, int32_t features_length) {
    (void)features_length;
    if (features[6] <= -710) {
        return 0;
    } else {
        if (features[7] <= 258) {
            if (features[6] <= 117) {
                if (features[5] <= -423) {
                    return 1;
                } else {
                    return 1;
                }
            } else {
                if (features[5] <= 344) {
                    return 2;
                } else {
                    return 1;
                }
            }
        } else {
            if (features[6] <= 0) {
                return 1;
            } else {
                if (features[7] <= 794) {
                    return 2;
                } else {
                    return 2;
                }
            }
        }
    }
}

static inline int32_t semg_gesture_model_predict(const int16_t *features, int32_t features_length) {
    int32_t votes[3] = {0, 0, 0};
    int32_t _class = -1;
    _class = semg_gesture_model_tree_0(features, features_length); votes[_class] += 1;
    _class = semg_gesture_model_tree_1(features, features_length); votes[_class] += 1;
    _class = semg_gesture_model_tree_2(features, features_length); votes[_class] += 1;
    _class = semg_gesture_model_tree_3(features, features_length); votes[_class] += 1;
    _class = semg_gesture_model_tree_4(features, features_length); votes[_class] += 1;
    _class = semg_gesture_model_tree_5(features, features_length); votes[_class] += 1;
    _class = semg_gesture_model_tree_6(features, features_length); votes[_class] += 1;
    _class = semg_gesture_model_tree_7(features, features_length); votes[_class] += 1;
    _class = semg_gesture_model_tree_8(features, features_length); votes[_class] += 1;
    _class = semg_gesture_model_tree_9(features, features_length); votes[_class] += 1;
    _class = semg_gesture_model_tree_10(features, features_length); votes[_class] += 1;
    _class = semg_gesture_model_tree_11(features, features_length); votes[_class] += 1;
    _class = semg_gesture_model_tree_12(features, features_length); votes[_class] += 1;
    _class = semg_gesture_model_tree_13(features, features_length); votes[_class] += 1;
    _class = semg_gesture_model_tree_14(features, features_length); votes[_class] += 1;
    int32_t best = 0;
    for (int32_t i = 1; i < 3; i++) {
        if (votes[i] > votes[best]) best = i;
    }
    return best;
}

static inline int semg_gesture_model_predict_proba(const int16_t *features, int32_t features_length, float *out, int out_length) {
    for (int i = 0; i < out_length; i++) out[i] = 0.0f;
    int32_t _class = -1;
    _class = semg_gesture_model_tree_0(features, features_length); if (_class >= 0 && _class < out_length) out[_class] += 1.0f;
    _class = semg_gesture_model_tree_1(features, features_length); if (_class >= 0 && _class < out_length) out[_class] += 1.0f;
    _class = semg_gesture_model_tree_2(features, features_length); if (_class >= 0 && _class < out_length) out[_class] += 1.0f;
    _class = semg_gesture_model_tree_3(features, features_length); if (_class >= 0 && _class < out_length) out[_class] += 1.0f;
    _class = semg_gesture_model_tree_4(features, features_length); if (_class >= 0 && _class < out_length) out[_class] += 1.0f;
    _class = semg_gesture_model_tree_5(features, features_length); if (_class >= 0 && _class < out_length) out[_class] += 1.0f;
    _class = semg_gesture_model_tree_6(features, features_length); if (_class >= 0 && _class < out_length) out[_class] += 1.0f;
    _class = semg_gesture_model_tree_7(features, features_length); if (_class >= 0 && _class < out_length) out[_class] += 1.0f;
    _class = semg_gesture_model_tree_8(features, features_length); if (_class >= 0 && _class < out_length) out[_class] += 1.0f;
    _class = semg_gesture_model_tree_9(features, features_length); if (_class >= 0 && _class < out_length) out[_class] += 1.0f;
    _class = semg_gesture_model_tree_10(features, features_length); if (_class >= 0 && _class < out_length) out[_class] += 1.0f;
    _class = semg_gesture_model_tree_11(features, features_length); if (_class >= 0 && _class < out_length) out[_class] += 1.0f;
    _class = semg_gesture_model_tree_12(features, features_length); if (_class >= 0 && _class < out_length) out[_class] += 1.0f;
    _class = semg_gesture_model_tree_13(features, features_length); if (_class >= 0 && _class < out_length) out[_class] += 1.0f;
    _class = semg_gesture_model_tree_14(features, features_length); if (_class >= 0 && _class < out_length) out[_class] += 1.0f;
    for (int i = 0; i < out_length; i++) out[i] /= 15.0f;
    return 0;
}

#define SEMG_MODEL_FEATURE_COUNT 8
#define SEMG_MODEL_CLASS_COUNT 3
#define SEMG_MODEL_ZSCORE_SCALE 1000.0f
static const float semg_model_feature_mean[SEMG_MODEL_FEATURE_COUNT] = { 100.000000f, 80.000000f, 15000.000000f, 60.000000f, 50.721554f, 40.616878f, 5362.649746f, 37.052453f };
static const float semg_model_feature_scale[SEMG_MODEL_FEATURE_COUNT] = { 100.000000f, 80.000000f, 15000.000000f, 10.000000f, 15.269494f, 11.371629f, 1815.452174f, 5.597826f };
static const int32_t semg_model_class_ids[SEMG_MODEL_CLASS_COUNT] = { 0, 1, 6 };
