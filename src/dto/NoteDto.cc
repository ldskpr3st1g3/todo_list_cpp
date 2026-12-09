#include "NoteDto.h"
#include "models/Notes.h"
#include "models/UsersNotes.h"
using drogon_model::notes_db::Notes;
using drogon_model::notes_db::UsersNotes;

NoteDto::NoteDto(const Notes &note) {
  id_ = note.getValueOfId();
  title_ = note.getValueOfTitle();
  created_at_ = note.getValueOfCreatedAt();
  if (note.getContent())
    content_ = note.getValueOfContent();
  if (note.getUpdatedAt())
    updated_at_ = note.getValueOfUpdatedAt();
}

auto NoteDto::toJson() const & -> Json::Value {
  Json::Value json;
  if (id_)
    json["id"] = *id_;
  if (title_)
    json["title"] = *title_;
  if (content_)
    json["content"] = *content_;
  if (created_at_)
    json["created_at"] = (*created_at_).toFormattedString(0);
  if (updated_at_)
    json["updated_at"] = (*updated_at_).toFormattedString(0);
  if (owner_id_)
    json["owner_id"] = *owner_id_;
  if (owner_role_)
    json["owner_role"] = (*owner_role_);
  if (owner_username_)
    json["owner_username"] = (*owner_username_);
  if (owner_role_granted_at_)
    json["owner_role_granted_at"] =
        (*owner_role_granted_at_).toFormattedString(0);

  return json;
}

auto NoteDto::toJson() && -> Json::Value {
  Json::Value json;
  if (id_)
    json["id"] = std::move(*id_);
  if (title_)
    json["title"] = std::move(*title_);
  if (content_)
    json["content"] = std::move(*content_);
  if (created_at_)
    json["created_at"] = std::move(*created_at_).toFormattedString(0);
  if (updated_at_)
    json["updated_at"] = std::move(*updated_at_).toFormattedString(0);
  if (owner_id_)
    json["owner_id"] = std::move(*owner_id_);
  if (owner_role_)
    json["owner_role"] = std::move(*owner_role_);
  if (owner_username_)
    json["owner_username"] = std::move(*owner_username_);
  if (owner_role_granted_at_)
    json["owner_role_granted_at"] =
        std::move(*owner_role_granted_at_).toFormattedString(0);

  return json;
}

NoteDto::NoteDto(std::shared_ptr<Json::Value> json_ptr) {
  if (json_ptr->isMember("title"))
    title_ = (*json_ptr)["title"].asString();
  if (json_ptr->isMember("content"))
    content_ = (*json_ptr)["content"].asString();
}

auto NoteDto::addOwnersInfo(const UsersNotes &extra_info) -> void {
  if (extra_info.getRole())
    owner_role_ = extra_info.getValueOfRole();
  if (extra_info.getGrantedAt())
    owner_role_granted_at_ = extra_info.getValueOfGrantedAt();
}

auto NoteDto::toCreationModel() && -> Notes {
  Json::Value temp_json;
  Notes new_note;
  if (title_)
    temp_json["title"] = *title_;
  if (content_)
    temp_json["content"] = *content_;
  new_note.updateByJson(std::move(temp_json));
  return new_note;
}
